#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ota_manager: Over-the-air firmware update manager
static bool m0951_running = false;
static TaskHandle_t m0951_task = nullptr;
static uint32_t m0951_count = 0;
static uint32_t m0951_errors = 0;

static void m0951_run(void *) {
  m0951_count = 0;
  m0951_errors = 0;
  while (m0951_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0951_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0951_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0951_start(const String &q) {
  if (m0951_running)
    return false;
  m0951_running = true;
  xTaskCreate(m0951_run, "ota_manager", 4096, nullptr, 5, &m0951_task);
  return true;
}

static void m0951_stop() {
  m0951_running = false;
}

static void m0951_routes() {
  extern WebServer server;
  server.on("/api/ota manager/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ota manager", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ota manager/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ota manager");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ota manager/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0951_running ? 1 : 0) + ",\"count\":" +
                    String(m0951_count) + ",\"errors\":" + String(m0951_errors) + "}");
  });
}
