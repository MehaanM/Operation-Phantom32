#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dragonblood_detect: Detect Dragonblood-style timing attacks against SAE
static bool dd_running = false;
static TaskHandle_t dd_task = nullptr;
static uint32_t dd_count = 0;
static uint32_t dd_errors = 0;

static void dd_run(void *) {
  dd_count = 0;
  dd_errors = 0;
  while (dd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dd_start(const String &q) {
  if (dd_running)
    return false;
  dd_running = true;
  xTaskCreate(dd_run, "dragonblood_detect", 4096, nullptr, 5, &dd_task);
  return true;
}

static void dd_stop() {
  dd_running = false;
}

static void dd_routes() {
  extern WebServer server;
  server.on("/api/dragonblood detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dragonblood detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dragonblood detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dragonblood detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dragonblood detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dd_running ? 1 : 0) + ",\"count\":" + String(dd_count) +
                    ",\"errors\":" + String(dd_errors) + "}");
  });
}
