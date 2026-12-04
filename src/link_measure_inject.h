#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// link_measure_inject: Inject Link Measurement request frames for RSSI probing
static bool lmi_running = false;
static TaskHandle_t lmi_task = nullptr;
static uint32_t lmi_count = 0;
static uint32_t lmi_errors = 0;

static void lmi_run(void *) {
  lmi_count = 0;
  lmi_errors = 0;
  while (lmi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lmi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lmi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lmi_start(const String &q) {
  if (lmi_running)
    return false;
  lmi_running = true;
  xTaskCreate(lmi_run, "link_measure_inject", 4096, nullptr, 5, &lmi_task);
  return true;
}

static void lmi_stop() {
  lmi_running = false;
}

static void lmi_routes() {
  extern WebServer server;
  server.on("/api/link measure inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("link measure inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/link measure inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("link measure inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/link measure inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lmi_running ? 1 : 0) + ",\"count\":" + String(lmi_count) +
                    ",\"errors\":" + String(lmi_errors) + "}");
  });
}
