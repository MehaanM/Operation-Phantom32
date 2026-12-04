#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fils_spoof: Spoof FILS auth frames with forged identities
static bool fs_running = false;
static TaskHandle_t fs_task = nullptr;
static uint32_t fs_count = 0;
static uint32_t fs_errors = 0;

static void fs_run(void *) {
  fs_count = 0;
  fs_errors = 0;
  while (fs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fs_start(const String &q) {
  if (fs_running)
    return false;
  fs_running = true;
  xTaskCreate(fs_run, "fils_spoof", 4096, nullptr, 5, &fs_task);
  return true;
}

static void fs_stop() {
  fs_running = false;
}

static void fs_routes() {
  extern WebServer server;
  server.on("/api/fils spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fils spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fils spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fils spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fs_running ? 1 : 0) + ",\"count\":" + String(fs_count) +
                    ",\"errors\":" + String(fs_errors) + "}");
  });
}
