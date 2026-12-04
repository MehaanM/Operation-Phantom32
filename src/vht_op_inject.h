#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// vht_op_inject: Inject VHT Operation IE changes to force channel width change
static bool voi_running = false;
static TaskHandle_t voi_task = nullptr;
static uint32_t voi_count = 0;
static uint32_t voi_errors = 0;

static void voi_run(void *) {
  voi_count = 0;
  voi_errors = 0;
  while (voi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    voi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  voi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool voi_start(const String &q) {
  if (voi_running)
    return false;
  voi_running = true;
  xTaskCreate(voi_run, "vht_op_inject", 4096, nullptr, 5, &voi_task);
  return true;
}

static void voi_stop() {
  voi_running = false;
}

static void voi_routes() {
  extern WebServer server;
  server.on("/api/vht op inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("vht op inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/vht op inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("vht op inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vht op inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(voi_running ? 1 : 0) + ",\"count\":" + String(voi_count) +
                    ",\"errors\":" + String(voi_errors) + "}");
  });
}
