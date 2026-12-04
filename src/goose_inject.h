#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// goose_inject: Inject IEC 61850 GOOSE frames to protection relays
static bool gi1_running = false;
static TaskHandle_t gi1_task = nullptr;
static uint32_t gi1_count = 0;
static uint32_t gi1_errors = 0;

static void gi1_run(void *) {
  gi1_count = 0;
  gi1_errors = 0;
  while (gi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gi1_start(const String &q) {
  if (gi1_running)
    return false;
  gi1_running = true;
  xTaskCreate(gi1_run, "goose_inject", 4096, nullptr, 5, &gi1_task);
  return true;
}

static void gi1_stop() {
  gi1_running = false;
}

static void gi1_routes() {
  extern WebServer server;
  server.on("/api/goose inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("goose inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/goose inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("goose inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/goose inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gi1_running ? 1 : 0) + ",\"count\":" + String(gi1_count) +
                    ",\"errors\":" + String(gi1_errors) + "}");
  });
}
