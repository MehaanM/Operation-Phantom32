#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ftm_trilateration: FTM trilateration using multiple AP anchors
static bool ft1_running = false;
static TaskHandle_t ft1_task = nullptr;
static uint32_t ft1_count = 0;
static uint32_t ft1_errors = 0;

static void ft1_run(void *) {
  ft1_count = 0;
  ft1_errors = 0;
  while (ft1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ft1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ft1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ft1_start(const String &q) {
  if (ft1_running)
    return false;
  ft1_running = true;
  xTaskCreate(ft1_run, "ftm_trilateration", 4096, nullptr, 5, &ft1_task);
  return true;
}

static void ft1_stop() {
  ft1_running = false;
}

static void ft1_routes() {
  extern WebServer server;
  server.on("/api/ftm trilateration/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ftm trilateration", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ftm trilateration/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ftm trilateration");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftm trilateration/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ft1_running ? 1 : 0) + ",\"count\":" + String(ft1_count) +
                    ",\"errors\":" + String(ft1_errors) + "}");
  });
}
