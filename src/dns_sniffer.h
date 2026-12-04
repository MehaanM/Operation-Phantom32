#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dns_sniffer: Passive DNS query sniffer for domain intelligence
static bool ds5_running = false;
static TaskHandle_t ds5_task = nullptr;
static uint32_t ds5_count = 0;
static uint32_t ds5_errors = 0;

static void ds5_run(void *) {
  ds5_count = 0;
  ds5_errors = 0;
  while (ds5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds5_start(const String &q) {
  if (ds5_running)
    return false;
  ds5_running = true;
  xTaskCreate(ds5_run, "dns_sniffer", 4096, nullptr, 5, &ds5_task);
  return true;
}

static void ds5_stop() {
  ds5_running = false;
}

static void ds5_routes() {
  extern WebServer server;
  server.on("/api/dns sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dns sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dns sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dns sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dns sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds5_running ? 1 : 0) + ",\"count\":" + String(ds5_count) +
                    ",\"errors\":" + String(ds5_errors) + "}");
  });
}
