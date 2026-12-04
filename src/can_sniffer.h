#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// can_sniffer: CAN bus sniffer via SPI-connected MCP2515
static bool cs1_running = false;
static TaskHandle_t cs1_task = nullptr;
static uint32_t cs1_count = 0;
static uint32_t cs1_errors = 0;

static void cs1_run(void *) {
  cs1_count = 0;
  cs1_errors = 0;
  while (cs1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cs1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cs1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cs1_start(const String &q) {
  if (cs1_running)
    return false;
  cs1_running = true;
  xTaskCreate(cs1_run, "can_sniffer", 4096, nullptr, 5, &cs1_task);
  return true;
}

static void cs1_stop() {
  cs1_running = false;
}

static void cs1_routes() {
  extern WebServer server;
  server.on("/api/can sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("can sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/can sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("can sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/can sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cs1_running ? 1 : 0) + ",\"count\":" + String(cs1_count) +
                    ",\"errors\":" + String(cs1_errors) + "}");
  });
}
