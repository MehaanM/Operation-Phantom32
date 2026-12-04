#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_map_inject: Inject channel map changes in beacons
static bool m0643_running = false;
static TaskHandle_t m0643_task = nullptr;
static uint32_t m0643_count = 0;
static uint32_t m0643_errors = 0;

static void m0643_run(void *) {
  m0643_count = 0;
  m0643_errors = 0;
  while (m0643_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0643_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0643_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0643_start(const String &q) {
  if (m0643_running)
    return false;
  m0643_running = true;
  xTaskCreate(m0643_run, "channel_map_inject", 4096, nullptr, 5, &m0643_task);
  return true;
}

static void m0643_stop() {
  m0643_running = false;
}

static void m0643_routes() {
  extern WebServer server;
  server.on("/api/channel map inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel map inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel map inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel map inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel map inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0643_running ? 1 : 0) + ",\"count\":" +
                    String(m0643_count) + ",\"errors\":" + String(m0643_errors) + "}");
  });
}
