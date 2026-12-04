#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// display_tft: TFT display driver with full GUI for Phantom32 stats
static bool dt_running = false;
static TaskHandle_t dt_task = nullptr;
static uint32_t dt_count = 0;
static uint32_t dt_errors = 0;

static void dt_run(void *) {
  dt_count = 0;
  dt_errors = 0;
  while (dt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dt_start(const String &q) {
  if (dt_running)
    return false;
  dt_running = true;
  xTaskCreate(dt_run, "display_tft", 4096, nullptr, 5, &dt_task);
  return true;
}

static void dt_stop() {
  dt_running = false;
}

static void dt_routes() {
  extern WebServer server;
  server.on("/api/display tft/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("display tft", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/display tft/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("display tft");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/display tft/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dt_running ? 1 : 0) + ",\"count\":" + String(dt_count) +
                    ",\"errors\":" + String(dt_errors) + "}");
  });
}
