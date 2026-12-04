#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sdcard_reports: Save all reports to SD card in JSON format
static bool sr1_running = false;
static TaskHandle_t sr1_task = nullptr;
static uint32_t sr1_count = 0;
static uint32_t sr1_errors = 0;

static void sr1_run(void *) {
  sr1_count = 0;
  sr1_errors = 0;
  while (sr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sr1_start(const String &q) {
  if (sr1_running)
    return false;
  sr1_running = true;
  xTaskCreate(sr1_run, "sdcard_reports", 4096, nullptr, 5, &sr1_task);
  return true;
}

static void sr1_stop() {
  sr1_running = false;
}

static void sr1_routes() {
  extern WebServer server;
  server.on("/api/sdcard reports/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sdcard reports", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sdcard reports/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sdcard reports");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sdcard reports/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sr1_running ? 1 : 0) + ",\"count\":" + String(sr1_count) +
                    ",\"errors\":" + String(sr1_errors) + "}");
  });
}
