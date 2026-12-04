#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pim_inject: Inject PIM hello/join frames to manipulate multicast
static bool c3_044_running = false;
static TaskHandle_t c3_044_task = nullptr;
static uint32_t c3_044_count = 0;
static uint32_t c3_044_errors = 0;

static void c3_044_run(void *) {
  c3_044_count = 0;
  c3_044_errors = 0;
  while (c3_044_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_044_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_044_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_044_start(const String &q) {
  if (c3_044_running)
    return false;
  c3_044_running = true;
  xTaskCreate(c3_044_run, "pim_inject", 4096, nullptr, 5, &c3_044_task);
  return true;
}

static void c3_044_stop() {
  c3_044_running = false;
}

static void c3_044_routes() {
  extern WebServer server;
  server.on("/api/pim inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pim inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pim inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pim inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pim inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_044_running ? 1 : 0) + ",\"count\":" +
                    String(c3_044_count) + ",\"errors\":" + String(c3_044_errors) + "}");
  });
}
