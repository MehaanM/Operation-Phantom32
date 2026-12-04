#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// p2p_spoof: Spoof Wi-Fi P2P device capabilities and provision methods
static bool ps4_running = false;
static TaskHandle_t ps4_task = nullptr;
static uint32_t ps4_count = 0;
static uint32_t ps4_errors = 0;

static void ps4_run(void *) {
  ps4_count = 0;
  ps4_errors = 0;
  while (ps4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ps4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ps4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ps4_start(const String &q) {
  if (ps4_running)
    return false;
  ps4_running = true;
  xTaskCreate(ps4_run, "p2p_spoof", 4096, nullptr, 5, &ps4_task);
  return true;
}

static void ps4_stop() {
  ps4_running = false;
}

static void ps4_routes() {
  extern WebServer server;
  server.on("/api/p2p spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("p2p spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/p2p spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("p2p spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/p2p spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ps4_running ? 1 : 0) + ",\"count\":" + String(ps4_count) +
                    ",\"errors\":" + String(ps4_errors) + "}");
  });
}
