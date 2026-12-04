#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// threat_fusion: Fuse threat data from multiple detectors
static bool tf_running = false;
static TaskHandle_t tf_task = nullptr;
static uint32_t tf_count = 0;
static uint32_t tf_errors = 0;

static void tf_run(void *) {
  tf_count = 0;
  tf_errors = 0;
  while (tf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tf_start(const String &q) {
  if (tf_running)
    return false;
  tf_running = true;
  xTaskCreate(tf_run, "threat_fusion", 4096, nullptr, 5, &tf_task);
  return true;
}

static void tf_stop() {
  tf_running = false;
}

static void tf_routes() {
  extern WebServer server;
  server.on("/api/threat fusion/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("threat fusion", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/threat fusion/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("threat fusion");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/threat fusion/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tf_running ? 1 : 0) + ",\"count\":" + String(tf_count) +
                    ",\"errors\":" + String(tf_errors) + "}");
  });
}
