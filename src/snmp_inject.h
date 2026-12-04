#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// snmp_inject: Inject SNMP trap frames with crafted OID values
static bool c3_047_running = false;
static TaskHandle_t c3_047_task = nullptr;
static uint32_t c3_047_count = 0;
static uint32_t c3_047_errors = 0;

static void c3_047_run(void *) {
  c3_047_count = 0;
  c3_047_errors = 0;
  while (c3_047_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_047_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_047_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_047_start(const String &q) {
  if (c3_047_running)
    return false;
  c3_047_running = true;
  xTaskCreate(c3_047_run, "snmp_inject", 4096, nullptr, 5, &c3_047_task);
  return true;
}

static void c3_047_stop() {
  c3_047_running = false;
}

static void c3_047_routes() {
  extern WebServer server;
  server.on("/api/snmp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("snmp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/snmp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("snmp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/snmp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_047_running ? 1 : 0) + ",\"count\":" +
                    String(c3_047_count) + ",\"errors\":" + String(c3_047_errors) + "}");
  });
}
