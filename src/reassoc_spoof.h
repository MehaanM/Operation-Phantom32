#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// reassoc_spoof: Forge re-association frames with crafted capability sets
static bool m0605_running = false;
static TaskHandle_t m0605_task = nullptr;
static uint32_t m0605_count = 0;
static uint32_t m0605_errors = 0;

static void m0605_run(void *) {
  m0605_count = 0;
  m0605_errors = 0;
  while (m0605_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0605_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0605_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0605_start(const String &q) {
  if (m0605_running)
    return false;
  m0605_running = true;
  xTaskCreate(m0605_run, "reassoc_spoof", 4096, nullptr, 5, &m0605_task);
  return true;
}

static void m0605_stop() {
  m0605_running = false;
}

static void m0605_routes() {
  extern WebServer server;
  server.on("/api/reassoc spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("reassoc spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/reassoc spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("reassoc spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/reassoc spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0605_running ? 1 : 0) + ",\"count\":" +
                    String(m0605_count) + ",\"errors\":" + String(m0605_errors) + "}");
  });
}
