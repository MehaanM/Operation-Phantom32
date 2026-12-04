#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sigint_collector: Signals intelligence collection engine for 802.11
static bool sc_running = false;
static TaskHandle_t sc_task = nullptr;
static uint32_t sc_count = 0;
static uint32_t sc_errors = 0;

static void sc_run(void *) {
  sc_count = 0;
  sc_errors = 0;
  while (sc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sc_start(const String &q) {
  if (sc_running)
    return false;
  sc_running = true;
  xTaskCreate(sc_run, "sigint_collector", 4096, nullptr, 5, &sc_task);
  return true;
}

static void sc_stop() {
  sc_running = false;
}

static void sc_routes() {
  extern WebServer server;
  server.on("/api/sigint collector/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sigint collector", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sigint collector/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sigint collector");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sigint collector/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sc_running ? 1 : 0) + ",\"count\":" + String(sc_count) +
                    ",\"errors\":" + String(sc_errors) + "}");
  });
}
