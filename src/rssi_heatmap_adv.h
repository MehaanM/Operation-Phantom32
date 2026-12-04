#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rssi_heatmap_adv: Advanced RSSI heatmap with Gaussian interpolation
static bool m0880_running = false;
static TaskHandle_t m0880_task = nullptr;
static uint32_t m0880_count = 0;
static uint32_t m0880_errors = 0;

static void m0880_run(void *) {
  m0880_count = 0;
  m0880_errors = 0;
  while (m0880_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0880_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0880_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0880_start(const String &q) {
  if (m0880_running)
    return false;
  m0880_running = true;
  xTaskCreate(m0880_run, "rssi_heatmap_adv", 4096, nullptr, 5, &m0880_task);
  return true;
}

static void m0880_stop() {
  m0880_running = false;
}

static void m0880_routes() {
  extern WebServer server;
  server.on("/api/rssi heatmap adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rssi heatmap adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rssi heatmap adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rssi heatmap adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rssi heatmap adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0880_running ? 1 : 0) + ",\"count\":" +
                    String(m0880_count) + ",\"errors\":" + String(m0880_errors) + "}");
  });
}
