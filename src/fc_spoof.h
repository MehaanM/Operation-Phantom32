#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fc_spoof: Spoof Frame Control subtypes in replayed frames
static bool fs3_running = false;
static TaskHandle_t fs3_task = nullptr;
static uint32_t fs3_count = 0;
static uint32_t fs3_errors = 0;

static void fs3_run(void *) {
  fs3_count = 0;
  fs3_errors = 0;
  while (fs3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fs3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fs3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fs3_start(const String &q) {
  if (fs3_running)
    return false;
  fs3_running = true;
  xTaskCreate(fs3_run, "fc_spoof", 4096, nullptr, 5, &fs3_task);
  return true;
}

static void fs3_stop() {
  fs3_running = false;
}

static void fs3_routes() {
  extern WebServer server;
  server.on("/api/fc spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fc spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fc spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fc spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fc spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fs3_running ? 1 : 0) + ",\"count\":" + String(fs3_count) +
                    ",\"errors\":" + String(fs3_errors) + "}");
  });
}
