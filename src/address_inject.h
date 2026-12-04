#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// address_inject: Inject frames with arbitrary A1/A2/A3/A4 MAC addresses
static bool ai2_running = false;
static TaskHandle_t ai2_task = nullptr;
static uint32_t ai2_count = 0;
static uint32_t ai2_errors = 0;

static void ai2_run(void *) {
  ai2_count = 0;
  ai2_errors = 0;
  while (ai2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ai2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ai2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ai2_start(const String &q) {
  if (ai2_running)
    return false;
  ai2_running = true;
  xTaskCreate(ai2_run, "address_inject", 4096, nullptr, 5, &ai2_task);
  return true;
}

static void ai2_stop() {
  ai2_running = false;
}

static void ai2_routes() {
  extern WebServer server;
  server.on("/api/address inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("address inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/address inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("address inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/address inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ai2_running ? 1 : 0) + ",\"count\":" + String(ai2_count) +
                    ",\"errors\":" + String(ai2_errors) + "}");
  });
}
