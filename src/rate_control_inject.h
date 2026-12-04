#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rate_control_inject: Inject frames with manipulated rate control IE values
static bool rci2_running = false;
static TaskHandle_t rci2_task = nullptr;
static uint32_t rci2_count = 0;
static uint32_t rci2_errors = 0;

static void rci2_run(void *) {
  rci2_count = 0;
  rci2_errors = 0;
  while (rci2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rci2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rci2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rci2_start(const String &q) {
  if (rci2_running)
    return false;
  rci2_running = true;
  xTaskCreate(rci2_run, "rate_control_inject", 4096, nullptr, 5, &rci2_task);
  return true;
}

static void rci2_stop() {
  rci2_running = false;
}

static void rci2_routes() {
  extern WebServer server;
  server.on("/api/rate control inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rate control inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rate control inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rate control inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rate control inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rci2_running ? 1 : 0) + ",\"count\":" +
                    String(rci2_count) + ",\"errors\":" + String(rci2_errors) + "}");
  });
}
