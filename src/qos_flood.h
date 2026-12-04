#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// qos_flood: Flood channel with high-priority QoS frames to starve other traffic
static bool qf_running = false;
static TaskHandle_t qf_task = nullptr;
static uint32_t qf_count = 0;
static uint32_t qf_errors = 0;

static void qf_run(void *) {
  qf_count = 0;
  qf_errors = 0;
  while (qf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    qf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  qf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool qf_start(const String &q) {
  if (qf_running)
    return false;
  qf_running = true;
  xTaskCreate(qf_run, "qos_flood", 4096, nullptr, 5, &qf_task);
  return true;
}

static void qf_stop() {
  qf_running = false;
}

static void qf_routes() {
  extern WebServer server;
  server.on("/api/qos flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("qos flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/qos flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("qos flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(qf_running ? 1 : 0) + ",\"count\":" + String(qf_count) +
                    ",\"errors\":" + String(qf_errors) + "}");
  });
}
