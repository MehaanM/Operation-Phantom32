#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wmm_inject: Inject WMM parameter set changes via action frames
static bool wi2_running = false;
static TaskHandle_t wi2_task = nullptr;
static uint32_t wi2_count = 0;
static uint32_t wi2_errors = 0;

static void wi2_run(void *) {
  wi2_count = 0;
  wi2_errors = 0;
  while (wi2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wi2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wi2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wi2_start(const String &q) {
  if (wi2_running)
    return false;
  wi2_running = true;
  xTaskCreate(wi2_run, "wmm_inject", 4096, nullptr, 5, &wi2_task);
  return true;
}

static void wi2_stop() {
  wi2_running = false;
}

static void wi2_routes() {
  extern WebServer server;
  server.on("/api/wmm inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wmm inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wmm inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wmm inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wmm inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wi2_running ? 1 : 0) + ",\"count\":" + String(wi2_count) +
                    ",\"errors\":" + String(wi2_errors) + "}");
  });
}
