#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// communication_graph: Communication pattern graph showing which devices talk
static bool cg_running = false;
static TaskHandle_t cg_task = nullptr;
static uint32_t cg_count = 0;
static uint32_t cg_errors = 0;

static void cg_run(void *) {
  cg_count = 0;
  cg_errors = 0;
  while (cg_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cg_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cg_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cg_start(const String &q) {
  if (cg_running)
    return false;
  cg_running = true;
  xTaskCreate(cg_run, "communication_graph", 4096, nullptr, 5, &cg_task);
  return true;
}

static void cg_stop() {
  cg_running = false;
}

static void cg_routes() {
  extern WebServer server;
  server.on("/api/communication graph/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("communication graph", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/communication graph/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("communication graph");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/communication graph/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cg_running ? 1 : 0) + ",\"count\":" + String(cg_count) +
                    ",\"errors\":" + String(cg_errors) + "}");
  });
}
