#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// http_inject: Inject content into unencrypted HTTP responses
static bool hi_running = false;
static TaskHandle_t hi_task = nullptr;
static uint32_t hi_count = 0;
static uint32_t hi_errors = 0;

static void hi_run(void *) {
  hi_count = 0;
  hi_errors = 0;
  while (hi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hi_start(const String &q) {
  if (hi_running)
    return false;
  hi_running = true;
  xTaskCreate(hi_run, "http_inject", 4096, nullptr, 5, &hi_task);
  return true;
}

static void hi_stop() {
  hi_running = false;
}

static void hi_routes() {
  extern WebServer server;
  server.on("/api/http inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("http inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/http inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("http inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/http inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hi_running ? 1 : 0) + ",\"count\":" + String(hi_count) +
                    ",\"errors\":" + String(hi_errors) + "}");
  });
}
