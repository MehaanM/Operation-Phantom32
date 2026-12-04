#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mbo_inject: Inject MBO transition rejection reason code frames
static bool mi6_running = false;
static TaskHandle_t mi6_task = nullptr;
static uint32_t mi6_count = 0;
static uint32_t mi6_errors = 0;

static void mi6_run(void *) {
  mi6_count = 0;
  mi6_errors = 0;
  while (mi6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi6_start(const String &q) {
  if (mi6_running)
    return false;
  mi6_running = true;
  xTaskCreate(mi6_run, "mbo_inject", 4096, nullptr, 5, &mi6_task);
  return true;
}

static void mi6_stop() {
  mi6_running = false;
}

static void mi6_routes() {
  extern WebServer server;
  server.on("/api/mbo inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mbo inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mbo inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mbo inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mbo inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi6_running ? 1 : 0) + ",\"count\":" + String(mi6_count) +
                    ",\"errors\":" + String(mi6_errors) + "}");
  });
}
