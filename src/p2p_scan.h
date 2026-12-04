#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// p2p_scan: Scan for Wi-Fi Direct P2P devices and groups
static bool ps3_running = false;
static TaskHandle_t ps3_task = nullptr;
static uint32_t ps3_count = 0;
static uint32_t ps3_errors = 0;

static void ps3_run(void *) {
  ps3_count = 0;
  ps3_errors = 0;
  while (ps3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ps3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ps3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ps3_start(const String &q) {
  if (ps3_running)
    return false;
  ps3_running = true;
  xTaskCreate(ps3_run, "p2p_scan", 4096, nullptr, 5, &ps3_task);
  return true;
}

static void ps3_stop() {
  ps3_running = false;
}

static void ps3_routes() {
  extern WebServer server;
  server.on("/api/p2p scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("p2p scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/p2p scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("p2p scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/p2p scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ps3_running ? 1 : 0) + ",\"count\":" + String(ps3_count) +
                    ",\"errors\":" + String(ps3_errors) + "}");
  });
}
