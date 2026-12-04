#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auto_block: Automatic blocking of flagged devices via deauth
static bool ab1_running = false;
static TaskHandle_t ab1_task = nullptr;
static uint32_t ab1_count = 0;
static uint32_t ab1_errors = 0;

static void ab1_run(void *) {
  ab1_count = 0;
  ab1_errors = 0;
  while (ab1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ab1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ab1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ab1_start(const String &q) {
  if (ab1_running)
    return false;
  ab1_running = true;
  xTaskCreate(ab1_run, "auto_block", 4096, nullptr, 5, &ab1_task);
  return true;
}

static void ab1_stop() {
  ab1_running = false;
}

static void ab1_routes() {
  extern WebServer server;
  server.on("/api/auto block/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auto block", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auto block/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auto block");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auto block/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ab1_running ? 1 : 0) + ",\"count\":" + String(ab1_count) +
                    ",\"errors\":" + String(ab1_errors) + "}");
  });
}
