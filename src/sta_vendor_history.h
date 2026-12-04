#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_vendor_history: Track vendor changes on a device (MAC randomization)
static bool m0679_running = false;
static TaskHandle_t m0679_task = nullptr;
static uint32_t m0679_count = 0;
static uint32_t m0679_errors = 0;

static void m0679_run(void *) {
  m0679_count = 0;
  m0679_errors = 0;
  while (m0679_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0679_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0679_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0679_start(const String &q) {
  if (m0679_running)
    return false;
  m0679_running = true;
  xTaskCreate(m0679_run, "sta_vendor_history", 4096, nullptr, 5, &m0679_task);
  return true;
}

static void m0679_stop() {
  m0679_running = false;
}

static void m0679_routes() {
  extern WebServer server;
  server.on("/api/sta vendor history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta vendor history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta vendor history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta vendor history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta vendor history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0679_running ? 1 : 0) + ",\"count\":" +
                    String(m0679_count) + ",\"errors\":" + String(m0679_errors) + "}");
  });
}
