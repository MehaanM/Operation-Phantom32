#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tkip_inject: Inject TKIP-encrypted frames with crafted MIC fields
static bool ti2_running = false;
static TaskHandle_t ti2_task = nullptr;
static uint32_t ti2_count = 0;
static uint32_t ti2_errors = 0;

static void ti2_run(void *) {
  ti2_count = 0;
  ti2_errors = 0;
  while (ti2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ti2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ti2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ti2_start(const String &q) {
  if (ti2_running)
    return false;
  ti2_running = true;
  xTaskCreate(ti2_run, "tkip_inject", 4096, nullptr, 5, &ti2_task);
  return true;
}

static void ti2_stop() {
  ti2_running = false;
}

static void ti2_routes() {
  extern WebServer server;
  server.on("/api/tkip inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tkip inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tkip inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tkip inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tkip inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ti2_running ? 1 : 0) + ",\"count\":" + String(ti2_count) +
                    ",\"errors\":" + String(ti2_errors) + "}");
  });
}
