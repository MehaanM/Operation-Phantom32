#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mbus_sniffer: Passive M-Bus wireless meter sniffer
static bool ms3_running = false;
static TaskHandle_t ms3_task = nullptr;
static uint32_t ms3_count = 0;
static uint32_t ms3_errors = 0;

static void ms3_run(void *) {
  ms3_count = 0;
  ms3_errors = 0;
  while (ms3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms3_start(const String &q) {
  if (ms3_running)
    return false;
  ms3_running = true;
  xTaskCreate(ms3_run, "mbus_sniffer", 4096, nullptr, 5, &ms3_task);
  return true;
}

static void ms3_stop() {
  ms3_running = false;
}

static void ms3_routes() {
  extern WebServer server;
  server.on("/api/mbus sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mbus sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mbus sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mbus sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mbus sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms3_running ? 1 : 0) + ",\"count\":" + String(ms3_count) +
                    ",\"errors\":" + String(ms3_errors) + "}");
  });
}
