#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ftm_ranging: 802.11mc Fine Timing Measurement ranging
static bool fr1_running = false;
static TaskHandle_t fr1_task = nullptr;
static uint32_t fr1_count = 0;
static uint32_t fr1_errors = 0;

static void fr1_run(void *) {
  fr1_count = 0;
  fr1_errors = 0;
  while (fr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fr1_start(const String &q) {
  if (fr1_running)
    return false;
  fr1_running = true;
  xTaskCreate(fr1_run, "ftm_ranging", 4096, nullptr, 5, &fr1_task);
  return true;
}

static void fr1_stop() {
  fr1_running = false;
}

static void fr1_routes() {
  extern WebServer server;
  server.on("/api/ftm ranging/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ftm ranging", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ftm ranging/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ftm ranging");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftm ranging/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fr1_running ? 1 : 0) + ",\"count\":" + String(fr1_count) +
                    ",\"errors\":" + String(fr1_errors) + "}");
  });
}
