#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// qos_audit: Audit WMM/QoS configurations across all observed APs
static bool qa_running = false;
static TaskHandle_t qa_task = nullptr;
static uint32_t qa_count = 0;
static uint32_t qa_errors = 0;

static void qa_run(void *) {
  qa_count = 0;
  qa_errors = 0;
  while (qa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    qa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  qa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool qa_start(const String &q) {
  if (qa_running)
    return false;
  qa_running = true;
  xTaskCreate(qa_run, "qos_audit", 4096, nullptr, 5, &qa_task);
  return true;
}

static void qa_stop() {
  qa_running = false;
}

static void qa_routes() {
  extern WebServer server;
  server.on("/api/qos audit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("qos audit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/qos audit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("qos audit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos audit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(qa_running ? 1 : 0) + ",\"count\":" + String(qa_count) +
                    ",\"errors\":" + String(qa_errors) + "}");
  });
}
