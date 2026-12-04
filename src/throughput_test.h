#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// throughput_test: Active throughput test via injected data frames
static bool tt3_running = false;
static TaskHandle_t tt3_task = nullptr;
static uint32_t tt3_count = 0;
static uint32_t tt3_errors = 0;

static void tt3_run(void *) {
  tt3_count = 0;
  tt3_errors = 0;
  while (tt3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tt3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tt3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tt3_start(const String &q) {
  if (tt3_running)
    return false;
  tt3_running = true;
  xTaskCreate(tt3_run, "throughput_test", 4096, nullptr, 5, &tt3_task);
  return true;
}

static void tt3_stop() {
  tt3_running = false;
}

static void tt3_routes() {
  extern WebServer server;
  server.on("/api/throughput test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("throughput test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/throughput test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("throughput test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/throughput test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tt3_running ? 1 : 0) + ",\"count\":" + String(tt3_count) +
                    ",\"errors\":" + String(tt3_errors) + "}");
  });
}
