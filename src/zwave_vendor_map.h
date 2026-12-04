#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_vendor_map: Build vendor map for discovered Z-Wave devices
static bool m0878_running = false;
static TaskHandle_t m0878_task = nullptr;
static uint32_t m0878_count = 0;
static uint32_t m0878_errors = 0;

static void m0878_run(void *) {
  m0878_count = 0;
  m0878_errors = 0;
  while (m0878_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0878_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0878_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0878_start(const String &q) {
  if (m0878_running)
    return false;
  m0878_running = true;
  xTaskCreate(m0878_run, "zwave_vendor_map", 4096, nullptr, 5, &m0878_task);
  return true;
}

static void m0878_stop() {
  m0878_running = false;
}

static void m0878_routes() {
  extern WebServer server;
  server.on("/api/zwave vendor map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave vendor map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave vendor map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave vendor map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave vendor map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0878_running ? 1 : 0) + ",\"count\":" +
                    String(m0878_count) + ",\"errors\":" + String(m0878_errors) + "}");
  });
}
