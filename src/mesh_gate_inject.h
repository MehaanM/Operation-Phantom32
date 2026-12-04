#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_gate_inject: Inject mesh gate announcement frames
static bool mgi_running = false;
static TaskHandle_t mgi_task = nullptr;
static uint32_t mgi_count = 0;
static uint32_t mgi_errors = 0;

static void mgi_run(void *) {
  mgi_count = 0;
  mgi_errors = 0;
  while (mgi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mgi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mgi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mgi_start(const String &q) {
  if (mgi_running)
    return false;
  mgi_running = true;
  xTaskCreate(mgi_run, "mesh_gate_inject", 4096, nullptr, 5, &mgi_task);
  return true;
}

static void mgi_stop() {
  mgi_running = false;
}

static void mgi_routes() {
  extern WebServer server;
  server.on("/api/mesh gate inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh gate inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh gate inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh gate inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh gate inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mgi_running ? 1 : 0) + ",\"count\":" + String(mgi_count) +
                    ",\"errors\":" + String(mgi_errors) + "}");
  });
}
