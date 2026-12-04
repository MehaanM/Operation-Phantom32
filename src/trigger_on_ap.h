#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// trigger_on_ap: Trigger a module automatically when a target AP appears
static bool toa_running = false;
static TaskHandle_t toa_task = nullptr;
static uint32_t toa_count = 0;
static uint32_t toa_errors = 0;

static void toa_run(void *) {
  toa_count = 0;
  toa_errors = 0;
  while (toa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    toa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  toa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool toa_start(const String &q) {
  if (toa_running)
    return false;
  toa_running = true;
  xTaskCreate(toa_run, "trigger_on_ap", 4096, nullptr, 5, &toa_task);
  return true;
}

static void toa_stop() {
  toa_running = false;
}

static void toa_routes() {
  extern WebServer server;
  server.on("/api/trigger on ap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("trigger on ap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/trigger on ap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("trigger on ap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/trigger on ap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(toa_running ? 1 : 0) + ",\"count\":" + String(toa_count) +
                    ",\"errors\":" + String(toa_errors) + "}");
  });
}
