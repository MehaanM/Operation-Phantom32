#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rip_inject: Inject RIP update frames with crafted route entries
static bool c3_040_running = false;
static TaskHandle_t c3_040_task = nullptr;
static uint32_t c3_040_count = 0;
static uint32_t c3_040_errors = 0;

static void c3_040_run(void *) {
  c3_040_count = 0;
  c3_040_errors = 0;
  while (c3_040_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_040_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_040_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_040_start(const String &q) {
  if (c3_040_running)
    return false;
  c3_040_running = true;
  xTaskCreate(c3_040_run, "rip_inject", 4096, nullptr, 5, &c3_040_task);
  return true;
}

static void c3_040_stop() {
  c3_040_running = false;
}

static void c3_040_routes() {
  extern WebServer server;
  server.on("/api/rip inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rip inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rip inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rip inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rip inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_040_running ? 1 : 0) + ",\"count\":" +
                    String(c3_040_count) + ",\"errors\":" + String(c3_040_errors) + "}");
  });
}
