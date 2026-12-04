#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_band_steering: Monitor AP band steering behaviour for 2.4/5 GHz
static bool m0700_running = false;
static TaskHandle_t m0700_task = nullptr;
static uint32_t m0700_count = 0;
static uint32_t m0700_errors = 0;

static void m0700_run(void *) {
  m0700_count = 0;
  m0700_errors = 0;
  while (m0700_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0700_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0700_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0700_start(const String &q) {
  if (m0700_running)
    return false;
  m0700_running = true;
  xTaskCreate(m0700_run, "ap_band_steering", 4096, nullptr, 5, &m0700_task);
  return true;
}

static void m0700_stop() {
  m0700_running = false;
}

static void m0700_routes() {
  extern WebServer server;
  server.on("/api/ap band steering/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap band steering", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap band steering/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap band steering");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap band steering/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0700_running ? 1 : 0) + ",\"count\":" +
                    String(m0700_count) + ",\"errors\":" + String(m0700_errors) + "}");
  });
}
