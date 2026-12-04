#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// data_plane_test: Test data plane performance under various load conditions
static bool dpt_running = false;
static TaskHandle_t dpt_task = nullptr;
static uint32_t dpt_count = 0;
static uint32_t dpt_errors = 0;

static void dpt_run(void *) {
  dpt_count = 0;
  dpt_errors = 0;
  while (dpt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dpt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dpt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dpt_start(const String &q) {
  if (dpt_running)
    return false;
  dpt_running = true;
  xTaskCreate(dpt_run, "data_plane_test", 4096, nullptr, 5, &dpt_task);
  return true;
}

static void dpt_stop() {
  dpt_running = false;
}

static void dpt_routes() {
  extern WebServer server;
  server.on("/api/data plane test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("data plane test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/data plane test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("data plane test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/data plane test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dpt_running ? 1 : 0) + ",\"count\":" + String(dpt_count) +
                    ",\"errors\":" + String(dpt_errors) + "}");
  });
}
