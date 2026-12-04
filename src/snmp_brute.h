#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// snmp_brute: Brute-force SNMP community strings on discovered devices
static bool c3_048_running = false;
static TaskHandle_t c3_048_task = nullptr;
static uint32_t c3_048_count = 0;
static uint32_t c3_048_errors = 0;

static void c3_048_run(void *) {
  c3_048_count = 0;
  c3_048_errors = 0;
  while (c3_048_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_048_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_048_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_048_start(const String &q) {
  if (c3_048_running)
    return false;
  c3_048_running = true;
  xTaskCreate(c3_048_run, "snmp_brute", 4096, nullptr, 5, &c3_048_task);
  return true;
}

static void c3_048_stop() {
  c3_048_running = false;
}

static void c3_048_routes() {
  extern WebServer server;
  server.on("/api/snmp brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("snmp brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/snmp brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("snmp brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/snmp brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_048_running ? 1 : 0) + ",\"count\":" +
                    String(c3_048_count) + ",\"errors\":" + String(c3_048_errors) + "}");
  });
}
