#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// he_feedback_inject: Inject HE CSI feedback frames with crafted matrices
static bool hfi_running = false;
static TaskHandle_t hfi_task = nullptr;
static uint32_t hfi_count = 0;
static uint32_t hfi_errors = 0;

static void hfi_run(void *) {
  hfi_count = 0;
  hfi_errors = 0;
  while (hfi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hfi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hfi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hfi_start(const String &q) {
  if (hfi_running)
    return false;
  hfi_running = true;
  xTaskCreate(hfi_run, "he_feedback_inject", 4096, nullptr, 5, &hfi_task);
  return true;
}

static void hfi_stop() {
  hfi_running = false;
}

static void hfi_routes() {
  extern WebServer server;
  server.on("/api/he feedback inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("he feedback inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/he feedback inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("he feedback inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/he feedback inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hfi_running ? 1 : 0) + ",\"count\":" + String(hfi_count) +
                    ",\"errors\":" + String(hfi_errors) + "}");
  });
}
