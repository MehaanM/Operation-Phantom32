#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// nan_inject: Inject NAN SDF (Service Discovery Frame) messages
static bool ni2_running = false;
static TaskHandle_t ni2_task = nullptr;
static uint32_t ni2_count = 0;
static uint32_t ni2_errors = 0;

static void ni2_run(void *) {
  ni2_count = 0;
  ni2_errors = 0;
  while (ni2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ni2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ni2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ni2_start(const String &q) {
  if (ni2_running)
    return false;
  ni2_running = true;
  xTaskCreate(ni2_run, "nan_inject", 4096, nullptr, 5, &ni2_task);
  return true;
}

static void ni2_stop() {
  ni2_running = false;
}

static void ni2_routes() {
  extern WebServer server;
  server.on("/api/nan inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("nan inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/nan inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("nan inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nan inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ni2_running ? 1 : 0) + ",\"count\":" + String(ni2_count) +
                    ",\"errors\":" + String(ni2_errors) + "}");
  });
}
