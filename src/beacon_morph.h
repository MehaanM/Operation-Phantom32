#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_morph: Gradually mutate beacon IEs while keeping clients associated
static bool bm_running = false;
static TaskHandle_t bm_task = nullptr;
static uint32_t bm_count = 0;
static uint32_t bm_errors = 0;

static void bm_run(void *) {
  bm_count = 0;
  bm_errors = 0;
  while (bm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bm_start(const String &q) {
  if (bm_running)
    return false;
  bm_running = true;
  xTaskCreate(bm_run, "beacon_morph", 4096, nullptr, 5, &bm_task);
  return true;
}

static void bm_stop() {
  bm_running = false;
}

static void bm_routes() {
  extern WebServer server;
  server.on("/api/beacon morph/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon morph", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon morph/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon morph");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon morph/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bm_running ? 1 : 0) + ",\"count\":" + String(bm_count) +
                    ",\"errors\":" + String(bm_errors) + "}");
  });
}
