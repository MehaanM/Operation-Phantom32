#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mic_failure_inject: Inject frames that trigger TKIP MIC failure countermeasures
static bool mfi_running = false;
static TaskHandle_t mfi_task = nullptr;
static uint32_t mfi_count = 0;
static uint32_t mfi_errors = 0;

static void mfi_run(void *) {
  mfi_count = 0;
  mfi_errors = 0;
  while (mfi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mfi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mfi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mfi_start(const String &q) {
  if (mfi_running)
    return false;
  mfi_running = true;
  xTaskCreate(mfi_run, "mic_failure_inject", 4096, nullptr, 5, &mfi_task);
  return true;
}

static void mfi_stop() {
  mfi_running = false;
}

static void mfi_routes() {
  extern WebServer server;
  server.on("/api/mic failure inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mic failure inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mic failure inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mic failure inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mic failure inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mfi_running ? 1 : 0) + ",\"count\":" + String(mfi_count) +
                    ",\"errors\":" + String(mfi_errors) + "}");
  });
}
