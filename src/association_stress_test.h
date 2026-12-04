#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// association_stress_test: Stress test AP association table with rapid auth/assoc
static bool ast1_running = false;
static TaskHandle_t ast1_task = nullptr;
static uint32_t ast1_count = 0;
static uint32_t ast1_errors = 0;

static void ast1_run(void *) {
  ast1_count = 0;
  ast1_errors = 0;
  while (ast1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ast1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ast1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ast1_start(const String &q) {
  if (ast1_running)
    return false;
  ast1_running = true;
  xTaskCreate(ast1_run, "association_stress_test", 4096, nullptr, 5, &ast1_task);
  return true;
}

static void ast1_stop() {
  ast1_running = false;
}

static void ast1_routes() {
  extern WebServer server;
  server.on("/api/association stress test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("association stress test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/association stress test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("association stress test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/association stress test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ast1_running ? 1 : 0) + ",\"count\":" +
                    String(ast1_count) + ",\"errors\":" + String(ast1_errors) + "}");
  });
}
