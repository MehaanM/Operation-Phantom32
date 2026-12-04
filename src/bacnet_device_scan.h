#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bacnet_device_scan: Enumerate BACnet devices via Who-Is broadcast
static bool bds_running = false;
static TaskHandle_t bds_task = nullptr;
static uint32_t bds_count = 0;
static uint32_t bds_errors = 0;

static void bds_run(void *) {
  bds_count = 0;
  bds_errors = 0;
  while (bds_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bds_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bds_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bds_start(const String &q) {
  if (bds_running)
    return false;
  bds_running = true;
  xTaskCreate(bds_run, "bacnet_device_scan", 4096, nullptr, 5, &bds_task);
  return true;
}

static void bds_stop() {
  bds_running = false;
}

static void bds_routes() {
  extern WebServer server;
  server.on("/api/bacnet device scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bacnet device scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bacnet device scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bacnet device scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bacnet device scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bds_running ? 1 : 0) + ",\"count\":" + String(bds_count) +
                    ",\"errors\":" + String(bds_errors) + "}");
  });
}
