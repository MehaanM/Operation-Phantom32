#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_peer_timing: Measure mesh peer establishment timing
static bool mpt_running = false;
static TaskHandle_t mpt_task = nullptr;
static uint32_t mpt_count = 0;
static uint32_t mpt_errors = 0;

static void mpt_run(void *) {
  mpt_count = 0;
  mpt_errors = 0;
  while (mpt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mpt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mpt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mpt_start(const String &q) {
  if (mpt_running)
    return false;
  mpt_running = true;
  xTaskCreate(mpt_run, "mesh_peer_timing", 4096, nullptr, 5, &mpt_task);
  return true;
}

static void mpt_stop() {
  mpt_running = false;
}

static void mpt_routes() {
  extern WebServer server;
  server.on("/api/mesh peer timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh peer timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh peer timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh peer timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh peer timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mpt_running ? 1 : 0) + ",\"count\":" + String(mpt_count) +
                    ",\"errors\":" + String(mpt_errors) + "}");
  });
}
