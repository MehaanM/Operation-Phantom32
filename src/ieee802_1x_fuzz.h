#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ieee802_1x_fuzz: Fuzz 802.1X EAPOL frame handling
static bool m0771_running = false;
static TaskHandle_t m0771_task = nullptr;
static uint32_t m0771_count = 0;
static uint32_t m0771_errors = 0;

static void m0771_run(void *) {
  m0771_count = 0;
  m0771_errors = 0;
  while (m0771_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0771_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0771_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0771_start(const String &q) {
  if (m0771_running)
    return false;
  m0771_running = true;
  xTaskCreate(m0771_run, "ieee802_1x_fuzz", 4096, nullptr, 5, &m0771_task);
  return true;
}

static void m0771_stop() {
  m0771_running = false;
}

static void m0771_routes() {
  extern WebServer server;
  server.on("/api/ieee802 1x fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ieee802 1x fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ieee802 1x fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ieee802 1x fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ieee802 1x fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0771_running ? 1 : 0) + ",\"count\":" +
                    String(m0771_count) + ",\"errors\":" + String(m0771_errors) + "}");
  });
}
