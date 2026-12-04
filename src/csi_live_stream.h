#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_live_stream: Live-stream CSI data over serial for real-time analysis
static bool m0887_running = false;
static TaskHandle_t m0887_task = nullptr;
static uint32_t m0887_count = 0;
static uint32_t m0887_errors = 0;

static void m0887_run(void *) {
  m0887_count = 0;
  m0887_errors = 0;
  while (m0887_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0887_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0887_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0887_start(const String &q) {
  if (m0887_running)
    return false;
  m0887_running = true;
  xTaskCreate(m0887_run, "csi_live_stream", 4096, nullptr, 5, &m0887_task);
  return true;
}

static void m0887_stop() {
  m0887_running = false;
}

static void m0887_routes() {
  extern WebServer server;
  server.on("/api/csi live stream/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi live stream", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi live stream/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi live stream");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi live stream/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0887_running ? 1 : 0) + ",\"count\":" +
                    String(m0887_count) + ",\"errors\":" + String(m0887_errors) + "}");
  });
}
