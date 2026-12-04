#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dnp3_sniffer: Passive DNP3 protocol traffic sniffer
static bool ds1_running = false;
static TaskHandle_t ds1_task = nullptr;
static uint32_t ds1_count = 0;
static uint32_t ds1_errors = 0;

static void ds1_run(void *) {
  ds1_count = 0;
  ds1_errors = 0;
  while (ds1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds1_start(const String &q) {
  if (ds1_running)
    return false;
  ds1_running = true;
  xTaskCreate(ds1_run, "dnp3_sniffer", 4096, nullptr, 5, &ds1_task);
  return true;
}

static void ds1_stop() {
  ds1_running = false;
}

static void ds1_routes() {
  extern WebServer server;
  server.on("/api/dnp3 sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dnp3 sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dnp3 sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dnp3 sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dnp3 sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds1_running ? 1 : 0) + ",\"count\":" + String(ds1_count) +
                    ",\"errors\":" + String(ds1_errors) + "}");
  });
}
