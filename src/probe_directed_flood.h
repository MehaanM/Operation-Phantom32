#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_directed_flood: Flood APs with directed probe requests for a target SSID
static bool m0616_running = false;
static TaskHandle_t m0616_task = nullptr;
static uint32_t m0616_count = 0;
static uint32_t m0616_errors = 0;

static void m0616_run(void *) {
  m0616_count = 0;
  m0616_errors = 0;
  while (m0616_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0616_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0616_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0616_start(const String &q) {
  if (m0616_running)
    return false;
  m0616_running = true;
  xTaskCreate(m0616_run, "probe_directed_flood", 4096, nullptr, 5, &m0616_task);
  return true;
}

static void m0616_stop() {
  m0616_running = false;
}

static void m0616_routes() {
  extern WebServer server;
  server.on("/api/probe directed flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe directed flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe directed flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe directed flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe directed flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0616_running ? 1 : 0) + ",\"count\":" +
                    String(m0616_count) + ",\"errors\":" + String(m0616_errors) + "}");
  });
}
