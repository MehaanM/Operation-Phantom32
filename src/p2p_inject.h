#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// p2p_inject: Inject Wi-Fi P2P action frames
static bool pi3_running = false;
static TaskHandle_t pi3_task = nullptr;
static uint32_t pi3_count = 0;
static uint32_t pi3_errors = 0;

static void pi3_run(void *) {
  pi3_count = 0;
  pi3_errors = 0;
  while (pi3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pi3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pi3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pi3_start(const String &q) {
  if (pi3_running)
    return false;
  pi3_running = true;
  xTaskCreate(pi3_run, "p2p_inject", 4096, nullptr, 5, &pi3_task);
  return true;
}

static void pi3_stop() {
  pi3_running = false;
}

static void pi3_routes() {
  extern WebServer server;
  server.on("/api/p2p inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("p2p inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/p2p inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("p2p inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/p2p inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pi3_running ? 1 : 0) + ",\"count\":" + String(pi3_count) +
                    ",\"errors\":" + String(pi3_errors) + "}");
  });
}
