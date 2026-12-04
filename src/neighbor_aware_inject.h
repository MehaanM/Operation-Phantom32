#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// neighbor_aware_inject: Inject NAN discovery and data path frames
static bool nai_running = false;
static TaskHandle_t nai_task = nullptr;
static uint32_t nai_count = 0;
static uint32_t nai_errors = 0;

static void nai_run(void *) {
  nai_count = 0;
  nai_errors = 0;
  while (nai_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nai_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nai_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nai_start(const String &q) {
  if (nai_running)
    return false;
  nai_running = true;
  xTaskCreate(nai_run, "neighbor_aware_inject", 4096, nullptr, 5, &nai_task);
  return true;
}

static void nai_stop() {
  nai_running = false;
}

static void nai_routes() {
  extern WebServer server;
  server.on("/api/neighbor aware inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("neighbor aware inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/neighbor aware inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("neighbor aware inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/neighbor aware inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nai_running ? 1 : 0) + ",\"count\":" + String(nai_count) +
                    ",\"errors\":" + String(nai_errors) + "}");
  });
}
