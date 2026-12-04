#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mqtt_payload_inject: Inject crafted MQTT payloads to trigger device actions
static bool mpi_running = false;
static TaskHandle_t mpi_task = nullptr;
static uint32_t mpi_count = 0;
static uint32_t mpi_errors = 0;

static void mpi_run(void *) {
  mpi_count = 0;
  mpi_errors = 0;
  while (mpi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mpi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mpi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mpi_start(const String &q) {
  if (mpi_running)
    return false;
  mpi_running = true;
  xTaskCreate(mpi_run, "mqtt_payload_inject", 4096, nullptr, 5, &mpi_task);
  return true;
}

static void mpi_stop() {
  mpi_running = false;
}

static void mpi_routes() {
  extern WebServer server;
  server.on("/api/mqtt payload inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mqtt payload inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mqtt payload inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mqtt payload inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mqtt payload inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mpi_running ? 1 : 0) + ",\"count\":" + String(mpi_count) +
                    ",\"errors\":" + String(mpi_errors) + "}");
  });
}
