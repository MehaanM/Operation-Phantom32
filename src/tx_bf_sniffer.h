#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tx_bf_sniffer: Dedicated transmit beamforming frame sniffer
static bool tbs_running = false;
static TaskHandle_t tbs_task = nullptr;
static uint32_t tbs_count = 0;
static uint32_t tbs_errors = 0;

static void tbs_run(void *) {
  tbs_count = 0;
  tbs_errors = 0;
  while (tbs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tbs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tbs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tbs_start(const String &q) {
  if (tbs_running)
    return false;
  tbs_running = true;
  xTaskCreate(tbs_run, "tx_bf_sniffer", 4096, nullptr, 5, &tbs_task);
  return true;
}

static void tbs_stop() {
  tbs_running = false;
}

static void tbs_routes() {
  extern WebServer server;
  server.on("/api/tx bf sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tx bf sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tx bf sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tx bf sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tx bf sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tbs_running ? 1 : 0) + ",\"count\":" + String(tbs_count) +
                    ",\"errors\":" + String(tbs_errors) + "}");
  });
}
