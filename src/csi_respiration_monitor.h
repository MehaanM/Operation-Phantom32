#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_respiration_monitor: Monitor breathing rate using WiFi CSI phase variations
static bool m0879_running = false;
static TaskHandle_t m0879_task = nullptr;
static uint32_t m0879_count = 0;
static uint32_t m0879_errors = 0;

static void m0879_run(void *) {
  m0879_count = 0;
  m0879_errors = 0;
  while (m0879_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0879_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0879_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0879_start(const String &q) {
  if (m0879_running)
    return false;
  m0879_running = true;
  xTaskCreate(m0879_run, "csi_respiration_monitor", 4096, nullptr, 5, &m0879_task);
  return true;
}

static void m0879_stop() {
  m0879_running = false;
}

static void m0879_routes() {
  extern WebServer server;
  server.on("/api/csi respiration monitor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi respiration monitor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi respiration monitor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi respiration monitor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi respiration monitor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0879_running ? 1 : 0) + ",\"count\":" +
                    String(m0879_count) + ",\"errors\":" + String(m0879_errors) + "}");
  });
}
