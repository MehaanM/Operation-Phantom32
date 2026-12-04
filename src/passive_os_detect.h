#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// passive_os_detect: Passive OS fingerprinting from WiFi frame characteristics
static bool m0780_running = false;
static TaskHandle_t m0780_task = nullptr;
static uint32_t m0780_count = 0;
static uint32_t m0780_errors = 0;

static void m0780_run(void *) {
  m0780_count = 0;
  m0780_errors = 0;
  while (m0780_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0780_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0780_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0780_start(const String &q) {
  if (m0780_running)
    return false;
  m0780_running = true;
  xTaskCreate(m0780_run, "passive_os_detect", 4096, nullptr, 5, &m0780_task);
  return true;
}

static void m0780_stop() {
  m0780_running = false;
}

static void m0780_routes() {
  extern WebServer server;
  server.on("/api/passive os detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("passive os detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/passive os detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("passive os detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/passive os detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0780_running ? 1 : 0) + ",\"count\":" +
                    String(m0780_count) + ",\"errors\":" + String(m0780_errors) + "}");
  });
}
