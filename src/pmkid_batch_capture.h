#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmkid_batch_capture: Capture PMKIDs from all visible APs simultaneously
static bool m0717_running = false;
static TaskHandle_t m0717_task = nullptr;
static uint32_t m0717_count = 0;
static uint32_t m0717_errors = 0;

static void m0717_run(void *) {
  m0717_count = 0;
  m0717_errors = 0;
  while (m0717_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0717_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0717_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0717_start(const String &q) {
  if (m0717_running)
    return false;
  m0717_running = true;
  xTaskCreate(m0717_run, "pmkid_batch_capture", 4096, nullptr, 5, &m0717_task);
  return true;
}

static void m0717_stop() {
  m0717_running = false;
}

static void m0717_routes() {
  extern WebServer server;
  server.on("/api/pmkid batch capture/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmkid batch capture", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmkid batch capture/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmkid batch capture");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmkid batch capture/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0717_running ? 1 : 0) + ",\"count\":" +
                    String(m0717_count) + ",\"errors\":" + String(m0717_errors) + "}");
  });
}
