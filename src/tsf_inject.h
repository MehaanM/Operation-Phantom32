#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tsf_inject: Inject frames with crafted TSF timestamp values
static bool ti5_running = false;
static TaskHandle_t ti5_task = nullptr;
static uint32_t ti5_count = 0;
static uint32_t ti5_errors = 0;

static void ti5_run(void *) {
  ti5_count = 0;
  ti5_errors = 0;
  while (ti5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ti5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ti5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ti5_start(const String &q) {
  if (ti5_running)
    return false;
  ti5_running = true;
  xTaskCreate(ti5_run, "tsf_inject", 4096, nullptr, 5, &ti5_task);
  return true;
}

static void ti5_stop() {
  ti5_running = false;
}

static void ti5_routes() {
  extern WebServer server;
  server.on("/api/tsf inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tsf inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tsf inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tsf inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tsf inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ti5_running ? 1 : 0) + ",\"count\":" + String(ti5_count) +
                    ",\"errors\":" + String(ti5_errors) + "}");
  });
}
