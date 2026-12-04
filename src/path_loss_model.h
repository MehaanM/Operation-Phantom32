#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// path_loss_model: Build an empirical path loss model from RSSI measurements
static bool plm_running = false;
static TaskHandle_t plm_task = nullptr;
static uint32_t plm_count = 0;
static uint32_t plm_errors = 0;

static void plm_run(void *) {
  plm_count = 0;
  plm_errors = 0;
  while (plm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    plm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  plm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool plm_start(const String &q) {
  if (plm_running)
    return false;
  plm_running = true;
  xTaskCreate(plm_run, "path_loss_model", 4096, nullptr, 5, &plm_task);
  return true;
}

static void plm_stop() {
  plm_running = false;
}

static void plm_routes() {
  extern WebServer server;
  server.on("/api/path loss model/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("path loss model", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/path loss model/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("path loss model");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/path loss model/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(plm_running ? 1 : 0) + ",\"count\":" + String(plm_count) +
                    ",\"errors\":" + String(plm_errors) + "}");
  });
}
