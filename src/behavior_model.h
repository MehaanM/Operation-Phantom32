#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// behavior_model: Statistical behaviour model for each observed device
static bool bm2_running = false;
static TaskHandle_t bm2_task = nullptr;
static uint32_t bm2_count = 0;
static uint32_t bm2_errors = 0;

static void bm2_run(void *) {
  bm2_count = 0;
  bm2_errors = 0;
  while (bm2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bm2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bm2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bm2_start(const String &q) {
  if (bm2_running)
    return false;
  bm2_running = true;
  xTaskCreate(bm2_run, "behavior_model", 4096, nullptr, 5, &bm2_task);
  return true;
}

static void bm2_stop() {
  bm2_running = false;
}

static void bm2_routes() {
  extern WebServer server;
  server.on("/api/behavior model/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("behavior model", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/behavior model/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("behavior model");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/behavior model/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bm2_running ? 1 : 0) + ",\"count\":" + String(bm2_count) +
                    ",\"errors\":" + String(bm2_errors) + "}");
  });
}
