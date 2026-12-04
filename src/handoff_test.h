#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handoff_test: Test fast BSS transition/handoff performance
static bool ht1_running = false;
static TaskHandle_t ht1_task = nullptr;
static uint32_t ht1_count = 0;
static uint32_t ht1_errors = 0;

static void ht1_run(void *) {
  ht1_count = 0;
  ht1_errors = 0;
  while (ht1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ht1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ht1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ht1_start(const String &q) {
  if (ht1_running)
    return false;
  ht1_running = true;
  xTaskCreate(ht1_run, "handoff_test", 4096, nullptr, 5, &ht1_task);
  return true;
}

static void ht1_stop() {
  ht1_running = false;
}

static void ht1_routes() {
  extern WebServer server;
  server.on("/api/handoff test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handoff test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handoff test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handoff test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handoff test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ht1_running ? 1 : 0) + ",\"count\":" + String(ht1_count) +
                    ",\"errors\":" + String(ht1_errors) + "}");
  });
}
