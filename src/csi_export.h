#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_export: Export CSI data to CSV for offline analysis
static bool m0886_running = false;
static TaskHandle_t m0886_task = nullptr;
static uint32_t m0886_count = 0;
static uint32_t m0886_errors = 0;

static void m0886_run(void *) {
  m0886_count = 0;
  m0886_errors = 0;
  while (m0886_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0886_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0886_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0886_start(const String &q) {
  if (m0886_running)
    return false;
  m0886_running = true;
  xTaskCreate(m0886_run, "csi_export", 4096, nullptr, 5, &m0886_task);
  return true;
}

static void m0886_stop() {
  m0886_running = false;
}

static void m0886_routes() {
  extern WebServer server;
  server.on("/api/csi export/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi export", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi export/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi export");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi export/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0886_running ? 1 : 0) + ",\"count\":" +
                    String(m0886_count) + ",\"errors\":" + String(m0886_errors) + "}");
  });
}
