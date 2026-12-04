#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rogue_ap_alert: Real-time alerts when rogue APs are detected on the channel
static bool raa_running = false;
static TaskHandle_t raa_task = nullptr;
static uint32_t raa_count = 0;
static uint32_t raa_errors = 0;

static void raa_run(void *) {
  raa_count = 0;
  raa_errors = 0;
  while (raa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    raa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  raa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool raa_start(const String &q) {
  if (raa_running)
    return false;
  raa_running = true;
  xTaskCreate(raa_run, "rogue_ap_alert", 4096, nullptr, 5, &raa_task);
  return true;
}

static void raa_stop() {
  raa_running = false;
}

static void raa_routes() {
  extern WebServer server;
  server.on("/api/rogue ap alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rogue ap alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rogue ap alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rogue ap alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rogue ap alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(raa_running ? 1 : 0) + ",\"count\":" + String(raa_count) +
                    ",\"errors\":" + String(raa_errors) + "}");
  });
}
