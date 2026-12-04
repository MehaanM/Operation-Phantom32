#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_topology: Build a full mesh network topology map
static bool mt_running = false;
static TaskHandle_t mt_task = nullptr;
static uint32_t mt_count = 0;
static uint32_t mt_errors = 0;

static void mt_run(void *) {
  mt_count = 0;
  mt_errors = 0;
  while (mt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mt_start(const String &q) {
  if (mt_running)
    return false;
  mt_running = true;
  xTaskCreate(mt_run, "mesh_topology", 4096, nullptr, 5, &mt_task);
  return true;
}

static void mt_stop() {
  mt_running = false;
}

static void mt_routes() {
  extern WebServer server;
  server.on("/api/mesh topology/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh topology", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh topology/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh topology");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh topology/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mt_running ? 1 : 0) + ",\"count\":" + String(mt_count) +
                    ",\"errors\":" + String(mt_errors) + "}");
  });
}
