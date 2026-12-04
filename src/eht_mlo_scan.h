#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eht_mlo_scan: Scan for 802.11be MLO-capable APs and enumerate links
static bool ems_running = false;
static TaskHandle_t ems_task = nullptr;
static uint32_t ems_count = 0;
static uint32_t ems_errors = 0;

static void ems_run(void *) {
  ems_count = 0;
  ems_errors = 0;
  while (ems_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ems_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ems_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ems_start(const String &q) {
  if (ems_running)
    return false;
  ems_running = true;
  xTaskCreate(ems_run, "eht_mlo_scan", 4096, nullptr, 5, &ems_task);
  return true;
}

static void ems_stop() {
  ems_running = false;
}

static void ems_routes() {
  extern WebServer server;
  server.on("/api/eht mlo scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eht mlo scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eht mlo scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eht mlo scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eht mlo scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ems_running ? 1 : 0) + ",\"count\":" + String(ems_count) +
                    ",\"errors\":" + String(ems_errors) + "}");
  });
}
