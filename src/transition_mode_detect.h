#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// transition_mode_detect: Detect WPA2/WPA3 transition mode misconfigurations
static bool tmd_running = false;
static TaskHandle_t tmd_task = nullptr;
static uint32_t tmd_count = 0;
static uint32_t tmd_errors = 0;

static void tmd_run(void *) {
  tmd_count = 0;
  tmd_errors = 0;
  while (tmd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tmd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tmd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tmd_start(const String &q) {
  if (tmd_running)
    return false;
  tmd_running = true;
  xTaskCreate(tmd_run, "transition_mode_detect", 4096, nullptr, 5, &tmd_task);
  return true;
}

static void tmd_stop() {
  tmd_running = false;
}

static void tmd_routes() {
  extern WebServer server;
  server.on("/api/transition mode detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("transition mode detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/transition mode detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("transition mode detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/transition mode detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tmd_running ? 1 : 0) + ",\"count\":" + String(tmd_count) +
                    ",\"errors\":" + String(tmd_errors) + "}");
  });
}
