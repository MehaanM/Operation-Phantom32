#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_firmware_estimate: Estimate AP firmware version from observed frame patterns
static bool m0692_running = false;
static TaskHandle_t m0692_task = nullptr;
static uint32_t m0692_count = 0;
static uint32_t m0692_errors = 0;

static void m0692_run(void *) {
  m0692_count = 0;
  m0692_errors = 0;
  while (m0692_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0692_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0692_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0692_start(const String &q) {
  if (m0692_running)
    return false;
  m0692_running = true;
  xTaskCreate(m0692_run, "ap_firmware_estimate", 4096, nullptr, 5, &m0692_task);
  return true;
}

static void m0692_stop() {
  m0692_running = false;
}

static void m0692_routes() {
  extern WebServer server;
  server.on("/api/ap firmware estimate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap firmware estimate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap firmware estimate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap firmware estimate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap firmware estimate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0692_running ? 1 : 0) + ",\"count\":" +
                    String(m0692_count) + ",\"errors\":" + String(m0692_errors) + "}");
  });
}
