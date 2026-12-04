#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// knx_sniffer: Passive KNX IP/TP traffic sniffer
static bool ks_running = false;
static TaskHandle_t ks_task = nullptr;
static uint32_t ks_count = 0;
static uint32_t ks_errors = 0;

static void ks_run(void *) {
  ks_count = 0;
  ks_errors = 0;
  while (ks_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ks_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ks_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ks_start(const String &q) {
  if (ks_running)
    return false;
  ks_running = true;
  xTaskCreate(ks_run, "knx_sniffer", 4096, nullptr, 5, &ks_task);
  return true;
}

static void ks_stop() {
  ks_running = false;
}

static void ks_routes() {
  extern WebServer server;
  server.on("/api/knx sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("knx sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/knx sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("knx sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/knx sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ks_running ? 1 : 0) + ",\"count\":" + String(ks_count) +
                    ",\"errors\":" + String(ks_errors) + "}");
  });
}
