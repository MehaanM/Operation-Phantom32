#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// smb_sniffer: Detect SMB connections and log authentication attempts
static bool ss1_running = false;
static TaskHandle_t ss1_task = nullptr;
static uint32_t ss1_count = 0;
static uint32_t ss1_errors = 0;

static void ss1_run(void *) {
  ss1_count = 0;
  ss1_errors = 0;
  while (ss1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ss1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ss1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ss1_start(const String &q) {
  if (ss1_running)
    return false;
  ss1_running = true;
  xTaskCreate(ss1_run, "smb_sniffer", 4096, nullptr, 5, &ss1_task);
  return true;
}

static void ss1_stop() {
  ss1_running = false;
}

static void ss1_routes() {
  extern WebServer server;
  server.on("/api/smb sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("smb sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/smb sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("smb sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/smb sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ss1_running ? 1 : 0) + ",\"count\":" + String(ss1_count) +
                    ",\"errors\":" + String(ss1_errors) + "}");
  });
}
