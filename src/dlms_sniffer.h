#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dlms_sniffer: DLMS/COSEM smart meter traffic sniffer
static bool ds2_running = false;
static TaskHandle_t ds2_task = nullptr;
static uint32_t ds2_count = 0;
static uint32_t ds2_errors = 0;

static void ds2_run(void *) {
  ds2_count = 0;
  ds2_errors = 0;
  while (ds2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds2_start(const String &q) {
  if (ds2_running)
    return false;
  ds2_running = true;
  xTaskCreate(ds2_run, "dlms_sniffer", 4096, nullptr, 5, &ds2_task);
  return true;
}

static void ds2_stop() {
  ds2_running = false;
}

static void ds2_routes() {
  extern WebServer server;
  server.on("/api/dlms sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dlms sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dlms sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dlms sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dlms sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds2_running ? 1 : 0) + ",\"count\":" + String(ds2_count) +
                    ",\"errors\":" + String(ds2_errors) + "}");
  });
}
