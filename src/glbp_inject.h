#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// glbp_inject: Inject GLBP hello frames to redirect gateway traffic
static bool c3_043_running = false;
static TaskHandle_t c3_043_task = nullptr;
static uint32_t c3_043_count = 0;
static uint32_t c3_043_errors = 0;

static void c3_043_run(void *) {
  c3_043_count = 0;
  c3_043_errors = 0;
  while (c3_043_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_043_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_043_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_043_start(const String &q) {
  if (c3_043_running)
    return false;
  c3_043_running = true;
  xTaskCreate(c3_043_run, "glbp_inject", 4096, nullptr, 5, &c3_043_task);
  return true;
}

static void c3_043_stop() {
  c3_043_running = false;
}

static void c3_043_routes() {
  extern WebServer server;
  server.on("/api/glbp inject/start", HTTP_POST, []() {
    bool ok = tool_start("glbp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/glbp inject/stop", HTTP_POST, []() {
    tool_stop("glbp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/glbp inject/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(c3_043_running ? 1 : 0) + ",\"count\":" +
                    String(c3_043_count) + ",\"errors\":" + String(c3_043_errors) + "}");
  });
}
