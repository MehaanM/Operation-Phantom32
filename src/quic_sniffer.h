#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// quic_sniffer: Passive QUIC/HTTP3 traffic sniffer
static bool c3_000_running = false;
static TaskHandle_t c3_000_task = nullptr;
static uint32_t c3_000_count = 0;
static uint32_t c3_000_errors = 0;

static void c3_000_run(void *) {
  c3_000_count = 0;
  c3_000_errors = 0;
  while (c3_000_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_000_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_000_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_000_start(const String &q) {
  if (c3_000_running)
    return false;
  c3_000_running = true;
  xTaskCreate(c3_000_run, "quic_sniffer", 4096, nullptr, 5, &c3_000_task);
  return true;
}

static void c3_000_stop() {
  c3_000_running = false;
}

static void c3_000_routes() {
  extern WebServer server;
  server.on("/api/quic sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("quic sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/quic sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("quic sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/quic sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_000_running ? 1 : 0) + ",\"count\":" +
                    String(c3_000_count) + ",\"errors\":" + String(c3_000_errors) + "}");
  });
}
