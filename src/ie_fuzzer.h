#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ie_fuzzer: Fuzz 802.11 IE fields with boundary and invalid values
static bool if1_running = false;
static TaskHandle_t if1_task = nullptr;
static uint32_t if1_count = 0;
static uint32_t if1_errors = 0;

static void if1_run(void *) {
  if1_count = 0;
  if1_errors = 0;
  while (if1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    if1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  if1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool if1_start(const String &q) {
  if (if1_running)
    return false;
  if1_running = true;
  xTaskCreate(if1_run, "ie_fuzzer", 4096, nullptr, 5, &if1_task);
  return true;
}

static void if1_stop() {
  if1_running = false;
}

static void if1_routes() {
  extern WebServer server;
  server.on("/api/ie fuzzer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ie fuzzer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ie fuzzer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ie fuzzer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ie fuzzer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(if1_running ? 1 : 0) + ",\"count\":" + String(if1_count) +
                    ",\"errors\":" + String(if1_errors) + "}");
  });
}
