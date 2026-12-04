#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_req_spoof: Spoof probe requests as specific known device fingerprints
static bool m0615_running = false;
static TaskHandle_t m0615_task = nullptr;
static uint32_t m0615_count = 0;
static uint32_t m0615_errors = 0;

static void m0615_run(void *) {
  m0615_count = 0;
  m0615_errors = 0;
  while (m0615_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0615_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0615_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0615_start(const String &q) {
  if (m0615_running)
    return false;
  m0615_running = true;
  xTaskCreate(m0615_run, "probe_req_spoof", 4096, nullptr, 5, &m0615_task);
  return true;
}

static void m0615_stop() {
  m0615_running = false;
}

static void m0615_routes() {
  extern WebServer server;
  server.on("/api/probe req spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe req spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe req spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe req spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe req spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0615_running ? 1 : 0) + ",\"count\":" +
                    String(m0615_count) + ",\"errors\":" + String(m0615_errors) + "}");
  });
}
