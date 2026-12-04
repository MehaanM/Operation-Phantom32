#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssid_max_length: Inject SSIDs at exact maximum (32-byte) length
static bool m0638_running = false;
static TaskHandle_t m0638_task = nullptr;
static uint32_t m0638_count = 0;
static uint32_t m0638_errors = 0;

static void m0638_run(void *) {
  m0638_count = 0;
  m0638_errors = 0;
  while (m0638_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0638_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0638_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0638_start(const String &q) {
  if (m0638_running)
    return false;
  m0638_running = true;
  xTaskCreate(m0638_run, "ssid_max_length", 4096, nullptr, 5, &m0638_task);
  return true;
}

static void m0638_stop() {
  m0638_running = false;
}

static void m0638_routes() {
  extern WebServer server;
  server.on("/api/ssid max length/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssid max length", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssid max length/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssid max length");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssid max length/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0638_running ? 1 : 0) + ",\"count\":" +
                    String(m0638_count) + ",\"errors\":" + String(m0638_errors) + "}");
  });
}
