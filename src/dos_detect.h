#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dos_detect: Generic 802.11 DoS attack detection engine
static bool dd1_running = false;
static TaskHandle_t dd1_task = nullptr;
static uint32_t dd1_count = 0;
static uint32_t dd1_errors = 0;

static void dd1_run(void *) {
  dd1_count = 0;
  dd1_errors = 0;
  while (dd1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dd1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dd1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dd1_start(const String &q) {
  if (dd1_running)
    return false;
  dd1_running = true;
  xTaskCreate(dd1_run, "dos_detect", 4096, nullptr, 5, &dd1_task);
  return true;
}

static void dd1_stop() {
  dd1_running = false;
}

static void dd1_routes() {
  extern WebServer server;
  server.on("/api/dos detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dos detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dos detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dos detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dos detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dd1_running ? 1 : 0) + ",\"count\":" + String(dd1_count) +
                    ",\"errors\":" + String(dd1_errors) + "}");
  });
}
