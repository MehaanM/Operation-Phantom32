#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ftm_indoor_location: Indoor location estimation using multiple FTM anchors
static bool fil_running = false;
static TaskHandle_t fil_task = nullptr;
static uint32_t fil_count = 0;
static uint32_t fil_errors = 0;

static void fil_run(void *) {
  fil_count = 0;
  fil_errors = 0;
  while (fil_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fil_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fil_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fil_start(const String &q) {
  if (fil_running)
    return false;
  fil_running = true;
  xTaskCreate(fil_run, "ftm_indoor_location", 4096, nullptr, 5, &fil_task);
  return true;
}

static void fil_stop() {
  fil_running = false;
}

static void fil_routes() {
  extern WebServer server;
  server.on("/api/ftm indoor location/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ftm indoor location", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ftm indoor location/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ftm indoor location");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftm indoor location/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fil_running ? 1 : 0) + ",\"count\":" + String(fil_count) +
                    ",\"errors\":" + String(fil_errors) + "}");
  });
}
