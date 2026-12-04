#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tablet_fingerprint: Tablet-specific device fingerprinting
static bool tf1_running = false;
static TaskHandle_t tf1_task = nullptr;
static uint32_t tf1_count = 0;
static uint32_t tf1_errors = 0;

static void tf1_run(void *) {
  tf1_count = 0;
  tf1_errors = 0;
  while (tf1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tf1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tf1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tf1_start(const String &q) {
  if (tf1_running)
    return false;
  tf1_running = true;
  xTaskCreate(tf1_run, "tablet_fingerprint", 4096, nullptr, 5, &tf1_task);
  return true;
}

static void tf1_stop() {
  tf1_running = false;
}

static void tf1_routes() {
  extern WebServer server;
  server.on("/api/tablet fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tablet fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tablet fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tablet fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tablet fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tf1_running ? 1 : 0) + ",\"count\":" + String(tf1_count) +
                    ",\"errors\":" + String(tf1_errors) + "}");
  });
}
