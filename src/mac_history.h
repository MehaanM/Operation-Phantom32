#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mac_history: Build MAC address history across all captures
static bool mh_running = false;
static TaskHandle_t mh_task = nullptr;
static uint32_t mh_count = 0;
static uint32_t mh_errors = 0;

static void mh_run(void *) {
  mh_count = 0;
  mh_errors = 0;
  while (mh_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mh_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mh_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mh_start(const String &q) {
  if (mh_running)
    return false;
  mh_running = true;
  xTaskCreate(mh_run, "mac_history", 4096, nullptr, 5, &mh_task);
  return true;
}

static void mh_stop() {
  mh_running = false;
}

static void mh_routes() {
  extern WebServer server;
  server.on("/api/mac history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mac history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mac history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mac history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mac history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mh_running ? 1 : 0) + ",\"count\":" + String(mh_count) +
                    ",\"errors\":" + String(mh_errors) + "}");
  });
}
