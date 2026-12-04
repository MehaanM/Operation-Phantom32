#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sdn_controller_scan: Scan for SDN WLAN controllers on the network
static bool scs_running = false;
static TaskHandle_t scs_task = nullptr;
static uint32_t scs_count = 0;
static uint32_t scs_errors = 0;

static void scs_run(void *) {
  scs_count = 0;
  scs_errors = 0;
  while (scs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    scs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  scs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool scs_start(const String &q) {
  if (scs_running)
    return false;
  scs_running = true;
  xTaskCreate(scs_run, "sdn_controller_scan", 4096, nullptr, 5, &scs_task);
  return true;
}

static void scs_stop() {
  scs_running = false;
}

static void scs_routes() {
  extern WebServer server;
  server.on("/api/sdn controller scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sdn controller scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sdn controller scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sdn controller scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sdn controller scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(scs_running ? 1 : 0) + ",\"count\":" + String(scs_count) +
                    ",\"errors\":" + String(scs_errors) + "}");
  });
}
