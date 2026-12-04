#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// length_field_inject: Inject frames with crafted length field values
static bool lfi_running = false;
static TaskHandle_t lfi_task = nullptr;
static uint32_t lfi_count = 0;
static uint32_t lfi_errors = 0;

static void lfi_run(void *) {
  lfi_count = 0;
  lfi_errors = 0;
  while (lfi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lfi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lfi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lfi_start(const String &q) {
  if (lfi_running)
    return false;
  lfi_running = true;
  xTaskCreate(lfi_run, "length_field_inject", 4096, nullptr, 5, &lfi_task);
  return true;
}

static void lfi_stop() {
  lfi_running = false;
}

static void lfi_routes() {
  extern WebServer server;
  server.on("/api/length field inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("length field inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/length field inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("length field inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/length field inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lfi_running ? 1 : 0) + ",\"count\":" + String(lfi_count) +
                    ",\"errors\":" + String(lfi_errors) + "}");
  });
}
