#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// twt_inject: Inject Target Wake Time negotiation frames
static bool ti1_running = false;
static TaskHandle_t ti1_task = nullptr;
static uint32_t ti1_count = 0;
static uint32_t ti1_errors = 0;

static void ti1_run(void *) {
  ti1_count = 0;
  ti1_errors = 0;
  while (ti1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ti1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ti1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ti1_start(const String &q) {
  if (ti1_running)
    return false;
  ti1_running = true;
  xTaskCreate(ti1_run, "twt_inject", 4096, nullptr, 5, &ti1_task);
  return true;
}

static void ti1_stop() {
  ti1_running = false;
}

static void ti1_routes() {
  extern WebServer server;
  server.on("/api/twt inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("twt inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/twt inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("twt inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/twt inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ti1_running ? 1 : 0) + ",\"count\":" + String(ti1_count) +
                    ",\"errors\":" + String(ti1_errors) + "}");
  });
}
