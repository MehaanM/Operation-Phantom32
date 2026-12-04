#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// forensic_snapshot: Take a full state snapshot of all running modules
static bool fs1_running = false;
static TaskHandle_t fs1_task = nullptr;
static uint32_t fs1_count = 0;
static uint32_t fs1_errors = 0;

static void fs1_run(void *) {
  fs1_count = 0;
  fs1_errors = 0;
  while (fs1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fs1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fs1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fs1_start(const String &q) {
  if (fs1_running)
    return false;
  fs1_running = true;
  xTaskCreate(fs1_run, "forensic_snapshot", 4096, nullptr, 5, &fs1_task);
  return true;
}

static void fs1_stop() {
  fs1_running = false;
}

static void fs1_routes() {
  extern WebServer server;
  server.on("/api/forensic snapshot/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("forensic snapshot", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/forensic snapshot/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("forensic snapshot");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/forensic snapshot/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fs1_running ? 1 : 0) + ",\"count\":" + String(fs1_count) +
                    ",\"errors\":" + String(fs1_errors) + "}");
  });
}
