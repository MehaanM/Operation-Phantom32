#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// header_inject: Inject 802.11 header with arbitrary FC/Duration/Seq values
static bool hi1_running = false;
static TaskHandle_t hi1_task = nullptr;
static uint32_t hi1_count = 0;
static uint32_t hi1_errors = 0;

static void hi1_run(void *) {
  hi1_count = 0;
  hi1_errors = 0;
  while (hi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hi1_start(const String &q) {
  if (hi1_running)
    return false;
  hi1_running = true;
  xTaskCreate(hi1_run, "header_inject", 4096, nullptr, 5, &hi1_task);
  return true;
}

static void hi1_stop() {
  hi1_running = false;
}

static void hi1_routes() {
  extern WebServer server;
  server.on("/api/header inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("header inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/header inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("header inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/header inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hi1_running ? 1 : 0) + ",\"count\":" + String(hi1_count) +
                    ",\"errors\":" + String(hi1_errors) + "}");
  });
}
