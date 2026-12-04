#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_vendor_map: Build vendor map for all discovered Matter devices
static bool m0833_running = false;
static TaskHandle_t m0833_task = nullptr;
static uint32_t m0833_count = 0;
static uint32_t m0833_errors = 0;

static void m0833_run(void *) {
  m0833_count = 0;
  m0833_errors = 0;
  while (m0833_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0833_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0833_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0833_start(const String &q) {
  if (m0833_running)
    return false;
  m0833_running = true;
  xTaskCreate(m0833_run, "matter_vendor_map", 4096, nullptr, 5, &m0833_task);
  return true;
}

static void m0833_stop() {
  m0833_running = false;
}

static void m0833_routes() {
  extern WebServer server;
  server.on("/api/matter vendor map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter vendor map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter vendor map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter vendor map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter vendor map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0833_running ? 1 : 0) + ",\"count\":" +
                    String(m0833_count) + ",\"errors\":" + String(m0833_errors) + "}");
  });
}
