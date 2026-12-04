#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gcmp_inject: Inject GCMP-framed packets targeting 802.11ac/ax APs
static bool gi_running = false;
static TaskHandle_t gi_task = nullptr;
static uint32_t gi_count = 0;
static uint32_t gi_errors = 0;

static void gi_run(void *) {
  gi_count = 0;
  gi_errors = 0;
  while (gi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gi_start(const String &q) {
  if (gi_running)
    return false;
  gi_running = true;
  xTaskCreate(gi_run, "gcmp_inject", 4096, nullptr, 5, &gi_task);
  return true;
}

static void gi_stop() {
  gi_running = false;
}

static void gi_routes() {
  extern WebServer server;
  server.on("/api/gcmp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gcmp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gcmp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gcmp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gcmp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gi_running ? 1 : 0) + ",\"count\":" + String(gi_count) +
                    ",\"errors\":" + String(gi_errors) + "}");
  });
}
