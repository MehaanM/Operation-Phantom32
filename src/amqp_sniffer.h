#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// amqp_sniffer: Passive AMQP traffic sniffer
static bool as3_running = false;
static TaskHandle_t as3_task = nullptr;
static uint32_t as3_count = 0;
static uint32_t as3_errors = 0;

static void as3_run(void *) {
  as3_count = 0;
  as3_errors = 0;
  while (as3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as3_start(const String &q) {
  if (as3_running)
    return false;
  as3_running = true;
  xTaskCreate(as3_run, "amqp_sniffer", 4096, nullptr, 5, &as3_task);
  return true;
}

static void as3_stop() {
  as3_running = false;
}

static void as3_routes() {
  extern WebServer server;
  server.on("/api/amqp sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("amqp sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/amqp sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("amqp sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/amqp sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as3_running ? 1 : 0) + ",\"count\":" + String(as3_count) +
                    ",\"errors\":" + String(as3_errors) + "}");
  });
}
