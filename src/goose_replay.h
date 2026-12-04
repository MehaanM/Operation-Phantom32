#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// goose_replay: Replay captured IEC 61850 GOOSE message streams
static bool gr_running = false;
static TaskHandle_t gr_task = nullptr;
static uint32_t gr_count = 0;
static uint32_t gr_errors = 0;

static void gr_run(void *) {
  gr_count = 0;
  gr_errors = 0;
  while (gr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gr_start(const String &q) {
  if (gr_running)
    return false;
  gr_running = true;
  xTaskCreate(gr_run, "goose_replay", 4096, nullptr, 5, &gr_task);
  return true;
}

static void gr_stop() {
  gr_running = false;
}

static void gr_routes() {
  extern WebServer server;
  server.on("/api/goose replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("goose replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/goose replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("goose replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/goose replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gr_running ? 1 : 0) + ",\"count\":" + String(gr_count) +
                    ",\"errors\":" + String(gr_errors) + "}");
  });
}
