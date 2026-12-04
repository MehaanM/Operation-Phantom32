#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_mesh_flood: Flood a BLE mesh network with relay messages
static bool bmf_running = false;
static TaskHandle_t bmf_task = nullptr;
static uint32_t bmf_count = 0;
static uint32_t bmf_errors = 0;

static void bmf_run(void *) {
  bmf_count = 0;
  bmf_errors = 0;
  while (bmf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bmf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bmf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bmf_start(const String &q) {
  if (bmf_running)
    return false;
  bmf_running = true;
  xTaskCreate(bmf_run, "ble_mesh_flood", 4096, nullptr, 5, &bmf_task);
  return true;
}

static void bmf_stop() {
  bmf_running = false;
}

static void bmf_routes() {
  extern WebServer server;
  server.on("/api/ble mesh flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble mesh flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble mesh flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble mesh flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble mesh flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bmf_running ? 1 : 0) + ",\"count\":" + String(bmf_count) +
                    ",\"errors\":" + String(bmf_errors) + "}");
  });
}
