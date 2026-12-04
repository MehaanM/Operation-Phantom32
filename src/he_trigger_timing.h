#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// he_trigger_timing: Measure 802.11ax trigger frame timing for AP profiling
static bool htt_running = false;
static TaskHandle_t htt_task = nullptr;
static uint32_t htt_count = 0;
static uint32_t htt_errors = 0;

static void htt_run(void *) {
  htt_count = 0;
  htt_errors = 0;
  while (htt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    htt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  htt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool htt_start(const String &q) {
  if (htt_running)
    return false;
  htt_running = true;
  xTaskCreate(htt_run, "he_trigger_timing", 4096, nullptr, 5, &htt_task);
  return true;
}

static void htt_stop() {
  htt_running = false;
}

static void htt_routes() {
  extern WebServer server;
  server.on("/api/he trigger timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("he trigger timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/he trigger timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("he trigger timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/he trigger timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(htt_running ? 1 : 0) + ",\"count\":" + String(htt_count) +
                    ",\"errors\":" + String(htt_errors) + "}");
  });
}
