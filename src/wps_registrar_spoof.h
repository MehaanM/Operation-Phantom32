#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_registrar_spoof: Spoof WPS Registrar to initiate unauthorized enrollment
static bool m0708_running = false;
static TaskHandle_t m0708_task = nullptr;
static uint32_t m0708_count = 0;
static uint32_t m0708_errors = 0;

static void m0708_run(void *) {
  m0708_count = 0;
  m0708_errors = 0;
  while (m0708_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0708_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0708_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0708_start(const String &q) {
  if (m0708_running)
    return false;
  m0708_running = true;
  xTaskCreate(m0708_run, "wps_registrar_spoof", 4096, nullptr, 5, &m0708_task);
  return true;
}

static void m0708_stop() {
  m0708_running = false;
}

static void m0708_routes() {
  extern WebServer server;
  server.on("/api/wps registrar spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps registrar spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps registrar spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps registrar spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps registrar spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0708_running ? 1 : 0) + ",\"count\":" +
                    String(m0708_count) + ",\"errors\":" + String(m0708_errors) + "}");
  });
}
