#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// batch_attack: Run multiple attacks simultaneously against different targets
static bool ba2_running = false;
static TaskHandle_t ba2_task = nullptr;
static uint32_t ba2_count = 0;
static uint32_t ba2_errors = 0;

static void ba2_run(void *) {
  ba2_count = 0;
  ba2_errors = 0;
  while (ba2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ba2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ba2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ba2_start(const String &q) {
  if (ba2_running)
    return false;
  ba2_running = true;
  xTaskCreate(ba2_run, "batch_attack", 4096, nullptr, 5, &ba2_task);
  return true;
}

static void ba2_stop() {
  ba2_running = false;
}

static void ba2_routes() {
  extern WebServer server;
  server.on("/api/batch attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("batch attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/batch attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("batch attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/batch attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ba2_running ? 1 : 0) + ",\"count\":" + String(ba2_count) +
                    ",\"errors\":" + String(ba2_errors) + "}");
  });
}
