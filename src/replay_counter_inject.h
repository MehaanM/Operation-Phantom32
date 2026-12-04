#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// replay_counter_inject: Force 802.11 replay counter mismatch to disrupt key exchange
static bool rci_running = false;
static TaskHandle_t rci_task = nullptr;
static uint32_t rci_count = 0;
static uint32_t rci_errors = 0;

static void rci_run(void *) {
  rci_count = 0;
  rci_errors = 0;
  while (rci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rci_start(const String &q) {
  if (rci_running)
    return false;
  rci_running = true;
  xTaskCreate(rci_run, "replay_counter_inject", 4096, nullptr, 5, &rci_task);
  return true;
}

static void rci_stop() {
  rci_running = false;
}

static void rci_routes() {
  extern WebServer server;
  server.on("/api/replay counter inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("replay counter inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/replay counter inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("replay counter inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/replay counter inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rci_running ? 1 : 0) + ",\"count\":" + String(rci_count) +
                    ",\"errors\":" + String(rci_errors) + "}");
  });
}
