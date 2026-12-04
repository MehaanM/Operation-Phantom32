#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// airtag_detect: Detect Apple AirTag trackers by BLE advertisement pattern
static bool ad_running = false;
static TaskHandle_t ad_task = nullptr;
static uint32_t ad_count = 0;
static uint32_t ad_errors = 0;

static void ad_run(void *) {
  ad_count = 0;
  ad_errors = 0;
  while (ad_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ad_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ad_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ad_start(const String &q) {
  if (ad_running)
    return false;
  ad_running = true;
  xTaskCreate(ad_run, "airtag_detect", 4096, nullptr, 5, &ad_task);
  return true;
}

static void ad_stop() {
  ad_running = false;
}

static void ad_routes() {
  extern WebServer server;
  server.on("/api/airtag detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("airtag detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/airtag detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("airtag detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/airtag detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ad_running ? 1 : 0) + ",\"count\":" + String(ad_count) +
                    ",\"errors\":" + String(ad_errors) + "}");
  });
}
