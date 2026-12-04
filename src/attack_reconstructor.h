#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// attack_reconstructor: Reconstruct attack sequences from captured frame data
static bool ar4_running = false;
static TaskHandle_t ar4_task = nullptr;
static uint32_t ar4_count = 0;
static uint32_t ar4_errors = 0;

static void ar4_run(void *) {
  ar4_count = 0;
  ar4_errors = 0;
  while (ar4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ar4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ar4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ar4_start(const String &q) {
  if (ar4_running)
    return false;
  ar4_running = true;
  xTaskCreate(ar4_run, "attack_reconstructor", 4096, nullptr, 5, &ar4_task);
  return true;
}

static void ar4_stop() {
  ar4_running = false;
}

static void ar4_routes() {
  extern WebServer server;
  server.on("/api/attack reconstructor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("attack reconstructor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/attack reconstructor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("attack reconstructor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/attack reconstructor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ar4_running ? 1 : 0) + ",\"count\":" + String(ar4_count) +
                    ",\"errors\":" + String(ar4_errors) + "}");
  });
}
