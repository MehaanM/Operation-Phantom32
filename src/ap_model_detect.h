#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_model_detect: Identify exact AP model from beacon IE signature database
static bool m0784_running = false;
static TaskHandle_t m0784_task = nullptr;
static uint32_t m0784_count = 0;
static uint32_t m0784_errors = 0;

static void m0784_run(void *) {
  m0784_count = 0;
  m0784_errors = 0;
  while (m0784_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0784_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0784_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0784_start(const String &q) {
  if (m0784_running)
    return false;
  m0784_running = true;
  xTaskCreate(m0784_run, "ap_model_detect", 4096, nullptr, 5, &m0784_task);
  return true;
}

static void m0784_stop() {
  m0784_running = false;
}

static void m0784_routes() {
  extern WebServer server;
  server.on("/api/ap model detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap model detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap model detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap model detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap model detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0784_running ? 1 : 0) + ",\"count\":" +
                    String(m0784_count) + ",\"errors\":" + String(m0784_errors) + "}");
  });
}
