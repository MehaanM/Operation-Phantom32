#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_config_inject: Inject mesh configuration action frames
static bool mci_running = false;
static TaskHandle_t mci_task = nullptr;
static uint32_t mci_count = 0;
static uint32_t mci_errors = 0;

static void mci_run(void *) {
  mci_count = 0;
  mci_errors = 0;
  while (mci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mci_start(const String &q) {
  if (mci_running)
    return false;
  mci_running = true;
  xTaskCreate(mci_run, "mesh_config_inject", 4096, nullptr, 5, &mci_task);
  return true;
}

static void mci_stop() {
  mci_running = false;
}

static void mci_routes() {
  extern WebServer server;
  server.on("/api/mesh config inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh config inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh config inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh config inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh config inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mci_running ? 1 : 0) + ",\"count\":" + String(mci_count) +
                    ",\"errors\":" + String(mci_errors) + "}");
  });
}
