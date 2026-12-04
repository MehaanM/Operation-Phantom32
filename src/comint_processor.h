#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// comint_processor: Process COMINT data to extract device communication patterns
static bool cp_running = false;
static TaskHandle_t cp_task = nullptr;
static uint32_t cp_count = 0;
static uint32_t cp_errors = 0;

static void cp_run(void *) {
  cp_count = 0;
  cp_errors = 0;
  while (cp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cp_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cp_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cp_start(const String &q) {
  if (cp_running)
    return false;
  cp_running = true;
  xTaskCreate(cp_run, "comint_processor", 4096, nullptr, 5, &cp_task);
  return true;
}

static void cp_stop() {
  cp_running = false;
}

static void cp_routes() {
  extern WebServer server;
  server.on("/api/comint processor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("comint processor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/comint processor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("comint processor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/comint processor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cp_running ? 1 : 0) + ",\"count\":" + String(cp_count) +
                    ",\"errors\":" + String(cp_errors) + "}");
  });
}
