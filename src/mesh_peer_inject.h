#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_peer_inject: Inject mesh peering open/confirm/close frames
static bool mpi1_running = false;
static TaskHandle_t mpi1_task = nullptr;
static uint32_t mpi1_count = 0;
static uint32_t mpi1_errors = 0;

static void mpi1_run(void *) {
  mpi1_count = 0;
  mpi1_errors = 0;
  while (mpi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mpi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mpi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mpi1_start(const String &q) {
  if (mpi1_running)
    return false;
  mpi1_running = true;
  xTaskCreate(mpi1_run, "mesh_peer_inject", 4096, nullptr, 5, &mpi1_task);
  return true;
}

static void mpi1_stop() {
  mpi1_running = false;
}

static void mpi1_routes() {
  extern WebServer server;
  server.on("/api/mesh peer inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh peer inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh peer inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh peer inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh peer inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mpi1_running ? 1 : 0) + ",\"count\":" +
                    String(mpi1_count) + ",\"errors\":" + String(mpi1_errors) + "}");
  });
}
