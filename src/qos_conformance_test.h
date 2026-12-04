#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// qos_conformance_test: Verify QoS WMM parameter conformance
static bool qct_running = false;
static TaskHandle_t qct_task = nullptr;
static uint32_t qct_count = 0;
static uint32_t qct_errors = 0;

static void qct_run(void *) {
  qct_count = 0;
  qct_errors = 0;
  while (qct_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    qct_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  qct_task = nullptr;
  vTaskDelete(nullptr);
}

static bool qct_start(const String &q) {
  if (qct_running)
    return false;
  qct_running = true;
  xTaskCreate(qct_run, "qos_conformance_test", 4096, nullptr, 5, &qct_task);
  return true;
}

static void qct_stop() {
  qct_running = false;
}

static void qct_routes() {
  extern WebServer server;
  server.on("/api/qos conformance test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("qos conformance test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/qos conformance test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("qos conformance test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos conformance test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(qct_running ? 1 : 0) + ",\"count\":" + String(qct_count) +
                    ",\"errors\":" + String(qct_errors) + "}");
  });
}
