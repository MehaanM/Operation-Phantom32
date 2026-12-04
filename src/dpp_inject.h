#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dpp_inject: Inject 802.11 Device Provisioning Protocol frames
static bool di2_running = false;
static TaskHandle_t di2_task = nullptr;
static uint32_t di2_count = 0;
static uint32_t di2_errors = 0;

static void di2_run(void *) {
  di2_count = 0;
  di2_errors = 0;
  while (di2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di2_start(const String &q) {
  if (di2_running)
    return false;
  di2_running = true;
  xTaskCreate(di2_run, "dpp_inject", 4096, nullptr, 5, &di2_task);
  return true;
}

static void di2_stop() {
  di2_running = false;
}

static void di2_routes() {
  extern WebServer server;
  server.on("/api/dpp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dpp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dpp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dpp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dpp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di2_running ? 1 : 0) + ",\"count\":" + String(di2_count) +
                    ",\"errors\":" + String(di2_errors) + "}");
  });
}
