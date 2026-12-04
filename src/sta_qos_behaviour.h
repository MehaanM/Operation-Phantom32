#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_qos_behaviour: Profile station QoS queue usage patterns
static bool m0683_running = false;
static TaskHandle_t m0683_task = nullptr;
static uint32_t m0683_count = 0;
static uint32_t m0683_errors = 0;

static void m0683_run(void *) {
  m0683_count = 0;
  m0683_errors = 0;
  while (m0683_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0683_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0683_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0683_start(const String &q) {
  if (m0683_running)
    return false;
  m0683_running = true;
  xTaskCreate(m0683_run, "sta_qos_behaviour", 4096, nullptr, 5, &m0683_task);
  return true;
}

static void m0683_stop() {
  m0683_running = false;
}

static void m0683_routes() {
  extern WebServer server;
  server.on("/api/sta qos behaviour/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta qos behaviour", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta qos behaviour/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta qos behaviour");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta qos behaviour/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0683_running ? 1 : 0) + ",\"count\":" +
                    String(m0683_count) + ",\"errors\":" + String(m0683_errors) + "}");
  });
}
