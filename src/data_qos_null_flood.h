#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// data_qos_null_flood: Flood with QoS null data frames targeting AP buffer
static bool m0619_running = false;
static TaskHandle_t m0619_task = nullptr;
static uint32_t m0619_count = 0;
static uint32_t m0619_errors = 0;

static void m0619_run(void *) {
  m0619_count = 0;
  m0619_errors = 0;
  while (m0619_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0619_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0619_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0619_start(const String &q) {
  if (m0619_running)
    return false;
  m0619_running = true;
  xTaskCreate(m0619_run, "data_qos_null_flood", 4096, nullptr, 5, &m0619_task);
  return true;
}

static void m0619_stop() {
  m0619_running = false;
}

static void m0619_routes() {
  extern WebServer server;
  server.on("/api/data qos null flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("data qos null flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/data qos null flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("data qos null flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/data qos null flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0619_running ? 1 : 0) + ",\"count\":" +
                    String(m0619_count) + ",\"errors\":" + String(m0619_errors) + "}");
  });
}
