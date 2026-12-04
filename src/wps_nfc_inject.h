#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_nfc_inject: Inject NFC-based WPS token frames
static bool m0711_running = false;
static TaskHandle_t m0711_task = nullptr;
static uint32_t m0711_count = 0;
static uint32_t m0711_errors = 0;

static void m0711_run(void *) {
  m0711_count = 0;
  m0711_errors = 0;
  while (m0711_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0711_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0711_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0711_start(const String &q) {
  if (m0711_running)
    return false;
  m0711_running = true;
  xTaskCreate(m0711_run, "wps_nfc_inject", 4096, nullptr, 5, &m0711_task);
  return true;
}

static void m0711_stop() {
  m0711_running = false;
}

static void m0711_routes() {
  extern WebServer server;
  server.on("/api/wps nfc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps nfc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps nfc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps nfc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps nfc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0711_running ? 1 : 0) + ",\"count\":" +
                    String(m0711_count) + ",\"errors\":" + String(m0711_errors) + "}");
  });
}
