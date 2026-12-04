#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// knx_inject: Inject KNX group write frames to control smart building devices
static bool ki_running = false;
static TaskHandle_t ki_task = nullptr;
static uint32_t ki_count = 0;
static uint32_t ki_errors = 0;

static void ki_run(void *) {
  ki_count = 0;
  ki_errors = 0;
  while (ki_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ki_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ki_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ki_start(const String &q) {
  if (ki_running)
    return false;
  ki_running = true;
  xTaskCreate(ki_run, "knx_inject", 4096, nullptr, 5, &ki_task);
  return true;
}

static void ki_stop() {
  ki_running = false;
}

static void ki_routes() {
  extern WebServer server;
  server.on("/api/knx inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("knx inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/knx inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("knx inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/knx inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ki_running ? 1 : 0) + ",\"count\":" + String(ki_count) +
                    ",\"errors\":" + String(ki_errors) + "}");
  });
}
