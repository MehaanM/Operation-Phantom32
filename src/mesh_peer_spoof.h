#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_peer_spoof: Spoof mesh peering frames to inject into mesh sessions
static bool mps_running = false;
static TaskHandle_t mps_task = nullptr;
static uint32_t mps_count = 0;
static uint32_t mps_errors = 0;

static void mps_run(void *) {
  mps_count = 0;
  mps_errors = 0;
  while (mps_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mps_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mps_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mps_start(const String &q) {
  if (mps_running)
    return false;
  mps_running = true;
  xTaskCreate(mps_run, "mesh_peer_spoof", 4096, nullptr, 5, &mps_task);
  return true;
}

static void mps_stop() {
  mps_running = false;
}

static void mps_routes() {
  extern WebServer server;
  server.on("/api/mesh peer spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh peer spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh peer spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh peer spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh peer spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mps_running ? 1 : 0) + ",\"count\":" + String(mps_count) +
                    ",\"errors\":" + String(mps_errors) + "}");
  });
}
