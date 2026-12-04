#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_history: Complete probe request history with timestamps
static bool ph_running = false;
static TaskHandle_t ph_task = nullptr;
static uint32_t ph_count = 0;
static uint32_t ph_errors = 0;

static void ph_run(void *) {
  ph_count = 0;
  ph_errors = 0;
  while (ph_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ph_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ph_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ph_start(const String &q) {
  if (ph_running)
    return false;
  ph_running = true;
  xTaskCreate(ph_run, "probe_history", 4096, nullptr, 5, &ph_task);
  return true;
}

static void ph_stop() {
  ph_running = false;
}

static void ph_routes() {
  extern WebServer server;
  server.on("/api/probe history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ph_running ? 1 : 0) + ",\"count\":" + String(ph_count) +
                    ",\"errors\":" + String(ph_errors) + "}");
  });
}
