#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_route_inject: Inject mesh path selection/modification frames
static bool mri_running = false;
static TaskHandle_t mri_task = nullptr;
static uint32_t mri_count = 0;
static uint32_t mri_errors = 0;

static void mri_run(void *) {
  mri_count = 0;
  mri_errors = 0;
  while (mri_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mri_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mri_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mri_start(const String &q) {
  if (mri_running)
    return false;
  mri_running = true;
  xTaskCreate(mri_run, "mesh_route_inject", 4096, nullptr, 5, &mri_task);
  return true;
}

static void mri_stop() {
  mri_running = false;
}

static void mri_routes() {
  extern WebServer server;
  server.on("/api/mesh route inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh route inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh route inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh route inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh route inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mri_running ? 1 : 0) + ",\"count\":" + String(mri_count) +
                    ",\"errors\":" + String(mri_errors) + "}");
  });
}
