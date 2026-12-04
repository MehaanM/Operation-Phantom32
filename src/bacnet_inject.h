#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bacnet_inject: Inject BACnet APDU frames to building automation devices
static bool bi_running = false;
static TaskHandle_t bi_task = nullptr;
static uint32_t bi_count = 0;
static uint32_t bi_errors = 0;

static void bi_run(void *) {
  bi_count = 0;
  bi_errors = 0;
  while (bi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bi_start(const String &q) {
  if (bi_running)
    return false;
  bi_running = true;
  xTaskCreate(bi_run, "bacnet_inject", 4096, nullptr, 5, &bi_task);
  return true;
}

static void bi_stop() {
  bi_running = false;
}

static void bi_routes() {
  extern WebServer server;
  server.on("/api/bacnet inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bacnet inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bacnet inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bacnet inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bacnet inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bi_running ? 1 : 0) + ",\"count\":" + String(bi_count) +
                    ",\"errors\":" + String(bi_errors) + "}");
  });
}
