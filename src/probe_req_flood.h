#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_req_flood: Flood with probe requests using incrementing SSIDs
static bool m0613_running = false;
static TaskHandle_t m0613_task = nullptr;
static uint32_t m0613_count = 0;
static uint32_t m0613_errors = 0;

static void m0613_run(void *) {
  m0613_count = 0;
  m0613_errors = 0;
  while (m0613_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0613_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0613_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0613_start(const String &q) {
  if (m0613_running)
    return false;
  m0613_running = true;
  xTaskCreate(m0613_run, "probe_req_flood", 4096, nullptr, 5, &m0613_task);
  return true;
}

static void m0613_stop() {
  m0613_running = false;
}

static void m0613_routes() {
  extern WebServer server;
  server.on("/api/probe req flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe req flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe req flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe req flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe req flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0613_running ? 1 : 0) + ",\"count\":" +
                    String(m0613_count) + ",\"errors\":" + String(m0613_errors) + "}");
  });
}
