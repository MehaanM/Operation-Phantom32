#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ack_spoof: Spoof ACK frames to cancel ongoing retransmission sequences
static bool as6_running = false;
static TaskHandle_t as6_task = nullptr;
static uint32_t as6_count = 0;
static uint32_t as6_errors = 0;

static void as6_run(void *) {
  as6_count = 0;
  as6_errors = 0;
  while (as6_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as6_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as6_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as6_start(const String &q) {
  if (as6_running)
    return false;
  as6_running = true;
  xTaskCreate(as6_run, "ack_spoof", 4096, nullptr, 5, &as6_task);
  return true;
}

static void as6_stop() {
  as6_running = false;
}

static void as6_routes() {
  extern WebServer server;
  server.on("/api/ack spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ack spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ack spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ack spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ack spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as6_running ? 1 : 0) + ",\"count\":" + String(as6_count) +
                    ",\"errors\":" + String(as6_errors) + "}");
  });
}
