#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_calibrate: Calibrate CSI measurements against known environment
static bool m0888_running = false;
static TaskHandle_t m0888_task = nullptr;
static uint32_t m0888_count = 0;
static uint32_t m0888_errors = 0;

static void m0888_run(void *) {
  m0888_count = 0;
  m0888_errors = 0;
  while (m0888_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0888_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0888_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0888_start(const String &q) {
  if (m0888_running)
    return false;
  m0888_running = true;
  xTaskCreate(m0888_run, "csi_calibrate", 4096, nullptr, 5, &m0888_task);
  return true;
}

static void m0888_stop() {
  m0888_running = false;
}

static void m0888_routes() {
  extern WebServer server;
  server.on("/api/csi calibrate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi calibrate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi calibrate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi calibrate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi calibrate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0888_running ? 1 : 0) + ",\"count\":" +
                    String(m0888_count) + ",\"errors\":" + String(m0888_errors) + "}");
  });
}
