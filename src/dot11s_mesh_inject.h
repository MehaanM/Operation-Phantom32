#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot11s_mesh_inject: Inject 802.11s mesh peering action frames
static bool dmi_running = false;
static TaskHandle_t dmi_task = nullptr;
static uint32_t dmi_count = 0;
static uint32_t dmi_errors = 0;

static void dmi_run(void *) {
  dmi_count = 0;
  dmi_errors = 0;
  while (dmi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dmi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dmi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dmi_start(const String &q) {
  if (dmi_running)
    return false;
  dmi_running = true;
  xTaskCreate(dmi_run, "dot11s_mesh_inject", 4096, nullptr, 5, &dmi_task);
  return true;
}

static void dmi_stop() {
  dmi_running = false;
}

static void dmi_routes() {
  extern WebServer server;
  server.on("/api/dot11s mesh inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot11s mesh inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot11s mesh inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot11s mesh inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot11s mesh inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dmi_running ? 1 : 0) + ",\"count\":" + String(dmi_count) +
                    ",\"errors\":" + String(dmi_errors) + "}");
  });
}
