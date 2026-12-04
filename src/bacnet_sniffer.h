#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bacnet_sniffer: Passive BACnet IP traffic sniffer
static bool bs_running = false;
static TaskHandle_t bs_task = nullptr;
static uint32_t bs_count = 0;
static uint32_t bs_errors = 0;

static void bs_run(void *) {
  bs_count = 0;
  bs_errors = 0;
  while (bs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bs_start(const String &q) {
  if (bs_running)
    return false;
  bs_running = true;
  xTaskCreate(bs_run, "bacnet_sniffer", 4096, nullptr, 5, &bs_task);
  return true;
}

static void bs_stop() {
  bs_running = false;
}

static void bs_routes() {
  extern WebServer server;
  server.on("/api/bacnet sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bacnet sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bacnet sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bacnet sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bacnet sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bs_running ? 1 : 0) + ",\"count\":" + String(bs_count) +
                    ",\"errors\":" + String(bs_errors) + "}");
  });
}
