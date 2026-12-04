#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_capacity_map: Map theoretical channel capacity from MCS/bandwidth data
static bool m0896_running = false;
static TaskHandle_t m0896_task = nullptr;
static uint32_t m0896_count = 0;
static uint32_t m0896_errors = 0;

static void m0896_run(void *) {
  m0896_count = 0;
  m0896_errors = 0;
  while (m0896_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0896_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0896_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0896_start(const String &q) {
  if (m0896_running)
    return false;
  m0896_running = true;
  xTaskCreate(m0896_run, "channel_capacity_map", 4096, nullptr, 5, &m0896_task);
  return true;
}

static void m0896_stop() {
  m0896_running = false;
}

static void m0896_routes() {
  extern WebServer server;
  server.on("/api/channel capacity map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel capacity map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel capacity map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel capacity map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel capacity map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0896_running ? 1 : 0) + ",\"count\":" +
                    String(m0896_count) + ",\"errors\":" + String(m0896_errors) + "}");
  });
}
