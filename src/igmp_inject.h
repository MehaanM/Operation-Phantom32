#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// igmp_inject: Inject IGMP membership report/leave frames
static bool c3_045_running = false;
static TaskHandle_t c3_045_task = nullptr;
static uint32_t c3_045_count = 0;
static uint32_t c3_045_errors = 0;

static void c3_045_run(void *) {
  c3_045_count = 0;
  c3_045_errors = 0;
  while (c3_045_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_045_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_045_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_045_start(const String &q) {
  if (c3_045_running)
    return false;
  c3_045_running = true;
  xTaskCreate(c3_045_run, "igmp_inject", 4096, nullptr, 5, &c3_045_task);
  return true;
}

static void c3_045_stop() {
  c3_045_running = false;
}

static void c3_045_routes() {
  extern WebServer server;
  server.on("/api/igmp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("igmp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/igmp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("igmp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/igmp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_045_running ? 1 : 0) + ",\"count\":" +
                    String(c3_045_count) + ",\"errors\":" + String(c3_045_errors) + "}");
  });
}
