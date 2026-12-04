#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// noise_characterize: Characterize noise floor spectral shape
static bool nc_running = false;
static TaskHandle_t nc_task = nullptr;
static uint32_t nc_count = 0;
static uint32_t nc_errors = 0;

static void nc_run(void *) {
  nc_count = 0;
  nc_errors = 0;
  while (nc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nc_start(const String &q) {
  if (nc_running)
    return false;
  nc_running = true;
  xTaskCreate(nc_run, "noise_characterize", 4096, nullptr, 5, &nc_task);
  return true;
}

static void nc_stop() {
  nc_running = false;
}

static void nc_routes() {
  extern WebServer server;
  server.on("/api/noise characterize/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("noise characterize", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/noise characterize/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("noise characterize");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/noise characterize/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nc_running ? 1 : 0) + ",\"count\":" + String(nc_count) +
                    ",\"errors\":" + String(nc_errors) + "}");
  });
}
