#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// neighbor_inject: Inject forged 802.11k Neighbor Report responses
static bool ni1_running = false;
static TaskHandle_t ni1_task = nullptr;
static uint32_t ni1_count = 0;
static uint32_t ni1_errors = 0;

static void ni1_run(void *) {
  ni1_count = 0;
  ni1_errors = 0;
  while (ni1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ni1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ni1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ni1_start(const String &q) {
  if (ni1_running)
    return false;
  ni1_running = true;
  xTaskCreate(ni1_run, "neighbor_inject", 4096, nullptr, 5, &ni1_task);
  return true;
}

static void ni1_stop() {
  ni1_running = false;
}

static void ni1_routes() {
  extern WebServer server;
  server.on("/api/neighbor inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("neighbor inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/neighbor inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("neighbor inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/neighbor inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ni1_running ? 1 : 0) + ",\"count\":" + String(ni1_count) +
                    ",\"errors\":" + String(ni1_errors) + "}");
  });
}
