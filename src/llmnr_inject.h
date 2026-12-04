#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// llmnr_inject: Inject LLMNR response frames for name poisoning
static bool c3_029_running = false;
static TaskHandle_t c3_029_task = nullptr;
static uint32_t c3_029_count = 0;
static uint32_t c3_029_errors = 0;

static void c3_029_run(void *) {
  c3_029_count = 0;
  c3_029_errors = 0;
  while (c3_029_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_029_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_029_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_029_start(const String &q) {
  if (c3_029_running)
    return false;
  c3_029_running = true;
  xTaskCreate(c3_029_run, "llmnr_inject", 4096, nullptr, 5, &c3_029_task);
  return true;
}

static void c3_029_stop() {
  c3_029_running = false;
}

static void c3_029_routes() {
  extern WebServer server;
  server.on("/api/llmnr inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("llmnr inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/llmnr inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("llmnr inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/llmnr inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_029_running ? 1 : 0) + ",\"count\":" +
                    String(c3_029_count) + ",\"errors\":" + String(c3_029_errors) + "}");
  });
}
