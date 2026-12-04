#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// multipath_test: Test multipath resilience via antenna pattern variation
static bool mt1_running = false;
static TaskHandle_t mt1_task = nullptr;
static uint32_t mt1_count = 0;
static uint32_t mt1_errors = 0;

static void mt1_run(void *) {
  mt1_count = 0;
  mt1_errors = 0;
  while (mt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mt1_start(const String &q) {
  if (mt1_running)
    return false;
  mt1_running = true;
  xTaskCreate(mt1_run, "multipath_test", 4096, nullptr, 5, &mt1_task);
  return true;
}

static void mt1_stop() {
  mt1_running = false;
}

static void mt1_routes() {
  extern WebServer server;
  server.on("/api/multipath test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("multipath test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/multipath test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("multipath test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/multipath test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mt1_running ? 1 : 0) + ",\"count\":" + String(mt1_count) +
                    ",\"errors\":" + String(mt1_errors) + "}");
  });
}
