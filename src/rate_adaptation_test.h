#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rate_adaptation_test: Test AP rate adaptation under changing signal conditions
static bool rat_running = false;
static TaskHandle_t rat_task = nullptr;
static uint32_t rat_count = 0;
static uint32_t rat_errors = 0;

static void rat_run(void *) {
  rat_count = 0;
  rat_errors = 0;
  while (rat_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rat_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rat_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rat_start(const String &q) {
  if (rat_running)
    return false;
  rat_running = true;
  xTaskCreate(rat_run, "rate_adaptation_test", 4096, nullptr, 5, &rat_task);
  return true;
}

static void rat_stop() {
  rat_running = false;
}

static void rat_routes() {
  extern WebServer server;
  server.on("/api/rate adaptation test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rate adaptation test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rate adaptation test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rate adaptation test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rate adaptation test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rat_running ? 1 : 0) + ",\"count\":" + String(rat_count) +
                    ",\"errors\":" + String(rat_errors) + "}");
  });
}
