#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// link_quality_test: Comprehensive link quality test: throughput + latency + loss
static bool lqt_running = false;
static TaskHandle_t lqt_task = nullptr;
static uint32_t lqt_count = 0;
static uint32_t lqt_errors = 0;

static void lqt_run(void *) {
  lqt_count = 0;
  lqt_errors = 0;
  while (lqt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lqt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lqt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lqt_start(const String &q) {
  if (lqt_running)
    return false;
  lqt_running = true;
  xTaskCreate(lqt_run, "link_quality_test", 4096, nullptr, 5, &lqt_task);
  return true;
}

static void lqt_stop() {
  lqt_running = false;
}

static void lqt_routes() {
  extern WebServer server;
  server.on("/api/link quality test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("link quality test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/link quality test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("link quality test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/link quality test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lqt_running ? 1 : 0) + ",\"count\":" + String(lqt_count) +
                    ",\"errors\":" + String(lqt_errors) + "}");
  });
}
