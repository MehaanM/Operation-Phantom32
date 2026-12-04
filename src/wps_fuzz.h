#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_fuzz: Fuzz WPS message processing in APs
static bool m0779_running = false;
static TaskHandle_t m0779_task = nullptr;
static uint32_t m0779_count = 0;
static uint32_t m0779_errors = 0;

static void m0779_run(void *) {
  m0779_count = 0;
  m0779_errors = 0;
  while (m0779_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0779_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0779_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0779_start(const String &q) {
  if (m0779_running)
    return false;
  m0779_running = true;
  xTaskCreate(m0779_run, "wps_fuzz", 4096, nullptr, 5, &m0779_task);
  return true;
}

static void m0779_stop() {
  m0779_running = false;
}

static void m0779_routes() {
  extern WebServer server;
  server.on("/api/wps fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0779_running ? 1 : 0) + ",\"count\":" +
                    String(m0779_count) + ",\"errors\":" + String(m0779_errors) + "}");
  });
}
