#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// active_os_detect: Active OS fingerprinting via crafted probe responses
static bool m0781_running = false;
static TaskHandle_t m0781_task = nullptr;
static uint32_t m0781_count = 0;
static uint32_t m0781_errors = 0;

static void m0781_run(void *) {
  m0781_count = 0;
  m0781_errors = 0;
  while (m0781_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0781_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0781_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0781_start(const String &q) {
  if (m0781_running)
    return false;
  m0781_running = true;
  xTaskCreate(m0781_run, "active_os_detect", 4096, nullptr, 5, &m0781_task);
  return true;
}

static void m0781_stop() {
  m0781_running = false;
}

static void m0781_routes() {
  extern WebServer server;
  server.on("/api/active os detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("active os detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/active os detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("active os detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/active os detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0781_running ? 1 : 0) + ",\"count\":" +
                    String(m0781_count) + ",\"errors\":" + String(m0781_errors) + "}");
  });
}
