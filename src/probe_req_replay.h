#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_req_replay: Replay captured probe request sequences
static bool m0614_running = false;
static TaskHandle_t m0614_task = nullptr;
static uint32_t m0614_count = 0;
static uint32_t m0614_errors = 0;

static void m0614_run(void *) {
  m0614_count = 0;
  m0614_errors = 0;
  while (m0614_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0614_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0614_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0614_start(const String &q) {
  if (m0614_running)
    return false;
  m0614_running = true;
  xTaskCreate(m0614_run, "probe_req_replay", 4096, nullptr, 5, &m0614_task);
  return true;
}

static void m0614_stop() {
  m0614_running = false;
}

static void m0614_routes() {
  extern WebServer server;
  server.on("/api/probe req replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe req replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe req replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe req replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe req replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0614_running ? 1 : 0) + ",\"count\":" +
                    String(m0614_count) + ",\"errors\":" + String(m0614_errors) + "}");
  });
}
