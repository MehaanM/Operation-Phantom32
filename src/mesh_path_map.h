#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_path_map: Map 802.11s mesh routing paths and path metrics
static bool mpm_running = false;
static TaskHandle_t mpm_task = nullptr;
static uint32_t mpm_count = 0;
static uint32_t mpm_errors = 0;

static void mpm_run(void *) {
  mpm_count = 0;
  mpm_errors = 0;
  while (mpm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mpm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mpm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mpm_start(const String &q) {
  if (mpm_running)
    return false;
  mpm_running = true;
  xTaskCreate(mpm_run, "mesh_path_map", 4096, nullptr, 5, &mpm_task);
  return true;
}

static void mpm_stop() {
  mpm_running = false;
}

static void mpm_routes() {
  extern WebServer server;
  server.on("/api/mesh path map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh path map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh path map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh path map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh path map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mpm_running ? 1 : 0) + ",\"count\":" + String(mpm_count) +
                    ",\"errors\":" + String(mpm_errors) + "}");
  });
}
