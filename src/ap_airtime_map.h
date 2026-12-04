#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_airtime_map: Map airtime usage per AP across the channel
static bool m0701_running = false;
static TaskHandle_t m0701_task = nullptr;
static uint32_t m0701_count = 0;
static uint32_t m0701_errors = 0;

static void m0701_run(void *) {
  m0701_count = 0;
  m0701_errors = 0;
  while (m0701_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0701_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0701_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0701_start(const String &q) {
  if (m0701_running)
    return false;
  m0701_running = true;
  xTaskCreate(m0701_run, "ap_airtime_map", 4096, nullptr, 5, &m0701_task);
  return true;
}

static void m0701_stop() {
  m0701_running = false;
}

static void m0701_routes() {
  extern WebServer server;
  server.on("/api/ap airtime map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap airtime map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap airtime map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap airtime map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap airtime map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0701_running ? 1 : 0) + ",\"count\":" +
                    String(m0701_count) + ",\"errors\":" + String(m0701_errors) + "}");
  });
}
