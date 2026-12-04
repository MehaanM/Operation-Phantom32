#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// geneve_inject: Inject Geneve-encapsulated overlay network frames
static bool c3_013_running = false;
static TaskHandle_t c3_013_task = nullptr;
static uint32_t c3_013_count = 0;
static uint32_t c3_013_errors = 0;

static void c3_013_run(void *) {
  c3_013_count = 0;
  c3_013_errors = 0;
  while (c3_013_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_013_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_013_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_013_start(const String &q) {
  if (c3_013_running)
    return false;
  c3_013_running = true;
  xTaskCreate(c3_013_run, "geneve_inject", 4096, nullptr, 5, &c3_013_task);
  return true;
}

static void c3_013_stop() {
  c3_013_running = false;
}

static void c3_013_routes() {
  extern WebServer server;
  server.on("/api/geneve inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("geneve inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/geneve inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("geneve inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/geneve inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_013_running ? 1 : 0) + ",\"count\":" +
                    String(c3_013_count) + ",\"errors\":" + String(c3_013_errors) + "}");
  });
}
