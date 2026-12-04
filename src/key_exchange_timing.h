#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// key_exchange_timing: Time key exchange to identify weak DH parameter choices
static bool ket_running = false;
static TaskHandle_t ket_task = nullptr;
static uint32_t ket_count = 0;
static uint32_t ket_errors = 0;

static void ket_run(void *) {
  ket_count = 0;
  ket_errors = 0;
  while (ket_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ket_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ket_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ket_start(const String &q) {
  if (ket_running)
    return false;
  ket_running = true;
  xTaskCreate(ket_run, "key_exchange_timing", 4096, nullptr, 5, &ket_task);
  return true;
}

static void ket_stop() {
  ket_running = false;
}

static void ket_routes() {
  extern WebServer server;
  server.on("/api/key exchange timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("key exchange timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/key exchange timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("key exchange timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/key exchange timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ket_running ? 1 : 0) + ",\"count\":" + String(ket_count) +
                    ",\"errors\":" + String(ket_errors) + "}");
  });
}
