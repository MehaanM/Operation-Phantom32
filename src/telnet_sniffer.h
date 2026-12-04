#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// telnet_sniffer: Passive Telnet credential sniffer
static bool ts_running = false;
static TaskHandle_t ts_task = nullptr;
static uint32_t ts_count = 0;
static uint32_t ts_errors = 0;

static void ts_run(void *) {
  ts_count = 0;
  ts_errors = 0;
  while (ts_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ts_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ts_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ts_start(const String &q) {
  if (ts_running)
    return false;
  ts_running = true;
  xTaskCreate(ts_run, "telnet_sniffer", 4096, nullptr, 5, &ts_task);
  return true;
}

static void ts_stop() {
  ts_running = false;
}

static void ts_routes() {
  extern WebServer server;
  server.on("/api/telnet sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("telnet sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/telnet sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("telnet sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/telnet sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ts_running ? 1 : 0) + ",\"count\":" + String(ts_count) +
                    ",\"errors\":" + String(ts_errors) + "}");
  });
}
