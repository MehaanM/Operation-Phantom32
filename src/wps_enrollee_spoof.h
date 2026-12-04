#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_enrollee_spoof: Spoof WPS Enrollee to harvest AP credentials
static bool m0709_running = false;
static TaskHandle_t m0709_task = nullptr;
static uint32_t m0709_count = 0;
static uint32_t m0709_errors = 0;

static void m0709_run(void *) {
  m0709_count = 0;
  m0709_errors = 0;
  while (m0709_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0709_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0709_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0709_start(const String &q) {
  if (m0709_running)
    return false;
  m0709_running = true;
  xTaskCreate(m0709_run, "wps_enrollee_spoof", 4096, nullptr, 5, &m0709_task);
  return true;
}

static void m0709_stop() {
  m0709_running = false;
}

static void m0709_routes() {
  extern WebServer server;
  server.on("/api/wps enrollee spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps enrollee spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps enrollee spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps enrollee spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps enrollee spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0709_running ? 1 : 0) + ",\"count\":" +
                    String(m0709_count) + ",\"errors\":" + String(m0709_errors) + "}");
  });
}
