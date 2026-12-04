#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// quiet_inject: Inject Quiet IE to suppress channel transmissions
static bool m0655_running = false;
static TaskHandle_t m0655_task = nullptr;
static uint32_t m0655_count = 0;
static uint32_t m0655_errors = 0;

static void m0655_run(void *) {
  m0655_count = 0;
  m0655_errors = 0;
  while (m0655_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0655_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0655_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0655_start(const String &q) {
  if (m0655_running)
    return false;
  m0655_running = true;
  xTaskCreate(m0655_run, "quiet_inject", 4096, nullptr, 5, &m0655_task);
  return true;
}

static void m0655_stop() {
  m0655_running = false;
}

static void m0655_routes() {
  extern WebServer server;
  server.on("/api/quiet inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("quiet inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/quiet inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("quiet inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/quiet inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0655_running ? 1 : 0) + ",\"count\":" +
                    String(m0655_count) + ",\"errors\":" + String(m0655_errors) + "}");
  });
}
