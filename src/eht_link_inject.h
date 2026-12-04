#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eht_link_inject: Inject EHT link reconfiguration frames
static bool eli_running = false;
static TaskHandle_t eli_task = nullptr;
static uint32_t eli_count = 0;
static uint32_t eli_errors = 0;

static void eli_run(void *) {
  eli_count = 0;
  eli_errors = 0;
  while (eli_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eli_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eli_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eli_start(const String &q) {
  if (eli_running)
    return false;
  eli_running = true;
  xTaskCreate(eli_run, "eht_link_inject", 4096, nullptr, 5, &eli_task);
  return true;
}

static void eli_stop() {
  eli_running = false;
}

static void eli_routes() {
  extern WebServer server;
  server.on("/api/eht link inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eht link inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eht link inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eht link inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eht link inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eli_running ? 1 : 0) + ",\"count\":" + String(eli_count) +
                    ",\"errors\":" + String(eli_errors) + "}");
  });
}
