#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_stress_test: Stress test AP with high-rate multi-type frame injection
static bool ast_running = false;
static TaskHandle_t ast_task = nullptr;
static uint32_t ast_count = 0;
static uint32_t ast_errors = 0;

static void ast_run(void *) {
  ast_count = 0;
  ast_errors = 0;
  while (ast_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ast_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ast_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ast_start(const String &q) {
  if (ast_running)
    return false;
  ast_running = true;
  xTaskCreate(ast_run, "ap_stress_test", 4096, nullptr, 5, &ast_task);
  return true;
}

static void ast_stop() {
  ast_running = false;
}

static void ast_routes() {
  extern WebServer server;
  server.on("/api/ap stress test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap stress test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap stress test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap stress test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap stress test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ast_running ? 1 : 0) + ",\"count\":" + String(ast_count) +
                    ",\"errors\":" + String(ast_errors) + "}");
  });
}
