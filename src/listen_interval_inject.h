#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// listen_interval_inject: Inject crafted listen interval values to manipulate buffering
static bool lii_running = false;
static TaskHandle_t lii_task = nullptr;
static uint32_t lii_count = 0;
static uint32_t lii_errors = 0;

static void lii_run(void *) {
  lii_count = 0;
  lii_errors = 0;
  while (lii_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lii_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lii_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lii_start(const String &q) {
  if (lii_running)
    return false;
  lii_running = true;
  xTaskCreate(lii_run, "listen_interval_inject", 4096, nullptr, 5, &lii_task);
  return true;
}

static void lii_stop() {
  lii_running = false;
}

static void lii_routes() {
  extern WebServer server;
  server.on("/api/listen interval inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("listen interval inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/listen interval inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("listen interval inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/listen interval inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lii_running ? 1 : 0) + ",\"count\":" + String(lii_count) +
                    ",\"errors\":" + String(lii_errors) + "}");
  });
}
