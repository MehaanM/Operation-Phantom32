#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_corrupt: Inject frames with deliberately corrupted fields
static bool fc1_running = false;
static TaskHandle_t fc1_task = nullptr;
static uint32_t fc1_count = 0;
static uint32_t fc1_errors = 0;

static void fc1_run(void *) {
  fc1_count = 0;
  fc1_errors = 0;
  while (fc1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fc1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fc1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fc1_start(const String &q) {
  if (fc1_running)
    return false;
  fc1_running = true;
  xTaskCreate(fc1_run, "frame_corrupt", 4096, nullptr, 5, &fc1_task);
  return true;
}

static void fc1_stop() {
  fc1_running = false;
}

static void fc1_routes() {
  extern WebServer server;
  server.on("/api/frame corrupt/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame corrupt", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame corrupt/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame corrupt");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame corrupt/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fc1_running ? 1 : 0) + ",\"count\":" + String(fc1_count) +
                    ",\"errors\":" + String(fc1_errors) + "}");
  });
}
