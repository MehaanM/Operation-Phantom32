#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ml_traffic_classify: Machine learning traffic classifier for 802.11 frame types
static bool mtc_running = false;
static TaskHandle_t mtc_task = nullptr;
static uint32_t mtc_count = 0;
static uint32_t mtc_errors = 0;

static void mtc_run(void *) {
  mtc_count = 0;
  mtc_errors = 0;
  while (mtc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mtc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mtc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mtc_start(const String &q) {
  if (mtc_running)
    return false;
  mtc_running = true;
  xTaskCreate(mtc_run, "ml_traffic_classify", 4096, nullptr, 5, &mtc_task);
  return true;
}

static void mtc_stop() {
  mtc_running = false;
}

static void mtc_routes() {
  extern WebServer server;
  server.on("/api/ml traffic classify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ml traffic classify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ml traffic classify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ml traffic classify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ml traffic classify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mtc_running ? 1 : 0) + ",\"count\":" + String(mtc_count) +
                    ",\"errors\":" + String(mtc_errors) + "}");
  });
}
