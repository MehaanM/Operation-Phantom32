#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// hsrp_inject: Inject HSRP hello frames to trigger gateway failover
static bool c3_041_running = false;
static TaskHandle_t c3_041_task = nullptr;
static uint32_t c3_041_count = 0;
static uint32_t c3_041_errors = 0;

static void c3_041_run(void *) {
  c3_041_count = 0;
  c3_041_errors = 0;
  while (c3_041_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_041_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_041_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_041_start(const String &q) {
  if (c3_041_running)
    return false;
  c3_041_running = true;
  xTaskCreate(c3_041_run, "hsrp_inject", 4096, nullptr, 5, &c3_041_task);
  return true;
}

static void c3_041_stop() {
  c3_041_running = false;
}

static void c3_041_routes() {
  extern WebServer server;
  server.on("/api/hsrp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("hsrp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/hsrp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("hsrp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/hsrp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_041_running ? 1 : 0) + ",\"count\":" +
                    String(c3_041_count) + ",\"errors\":" + String(c3_041_errors) + "}");
  });
}
