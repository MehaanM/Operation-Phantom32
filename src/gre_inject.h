#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gre_inject: Inject GRE-encapsulated frames
static bool c3_011_running = false;
static TaskHandle_t c3_011_task = nullptr;
static uint32_t c3_011_count = 0;
static uint32_t c3_011_errors = 0;

static void c3_011_run(void *) {
  c3_011_count = 0;
  c3_011_errors = 0;
  while (c3_011_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_011_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_011_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_011_start(const String &q) {
  if (c3_011_running)
    return false;
  c3_011_running = true;
  xTaskCreate(c3_011_run, "gre_inject", 4096, nullptr, 5, &c3_011_task);
  return true;
}

static void c3_011_stop() {
  c3_011_running = false;
}

static void c3_011_routes() {
  extern WebServer server;
  server.on("/api/gre inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gre inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gre inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gre inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gre inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_011_running ? 1 : 0) + ",\"count\":" +
                    String(c3_011_count) + ",\"errors\":" + String(c3_011_errors) + "}");
  });
}
