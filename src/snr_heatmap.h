#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// snr_heatmap: Signal-to-noise ratio heatmap
static bool m0901_running = false;
static TaskHandle_t m0901_task = nullptr;
static uint32_t m0901_count = 0;
static uint32_t m0901_errors = 0;

static void m0901_run(void *) {
  m0901_count = 0;
  m0901_errors = 0;
  while (m0901_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0901_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0901_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0901_start(const String &q) {
  if (m0901_running)
    return false;
  m0901_running = true;
  xTaskCreate(m0901_run, "snr_heatmap", 4096, nullptr, 5, &m0901_task);
  return true;
}

static void m0901_stop() {
  m0901_running = false;
}

static void m0901_routes() {
  extern WebServer server;
  server.on("/api/snr heatmap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("snr heatmap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/snr heatmap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("snr heatmap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/snr heatmap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0901_running ? 1 : 0) + ",\"count\":" +
                    String(m0901_count) + ",\"errors\":" + String(m0901_errors) + "}");
  });
}
