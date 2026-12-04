#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// co_channel_map: Map co-channel interference across the deployment
static bool m0742_running = false;
static TaskHandle_t m0742_task = nullptr;
static uint32_t m0742_count = 0;
static uint32_t m0742_errors = 0;

static void m0742_run(void *) {
  m0742_count = 0;
  m0742_errors = 0;
  while (m0742_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0742_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0742_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0742_start(const String &q) {
  if (m0742_running)
    return false;
  m0742_running = true;
  xTaskCreate(m0742_run, "co_channel_map", 4096, nullptr, 5, &m0742_task);
  return true;
}

static void m0742_stop() {
  m0742_running = false;
}

static void m0742_routes() {
  extern WebServer server;
  server.on("/api/co channel map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("co channel map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/co channel map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("co channel map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/co channel map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0742_running ? 1 : 0) + ",\"count\":" +
                    String(m0742_count) + ",\"errors\":" + String(m0742_errors) + "}");
  });
}
