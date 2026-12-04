#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wnm_inject: Inject 802.11v WNM action frames
static bool wi_running = false;
static TaskHandle_t wi_task = nullptr;
static uint32_t wi_count = 0;
static uint32_t wi_errors = 0;

static void wi_run(void *) {
  wi_count = 0;
  wi_errors = 0;
  while (wi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wi_start(const String &q) {
  if (wi_running)
    return false;
  wi_running = true;
  xTaskCreate(wi_run, "wnm_inject", 4096, nullptr, 5, &wi_task);
  return true;
}

static void wi_stop() {
  wi_running = false;
}

static void wi_routes() {
  extern WebServer server;
  server.on("/api/wnm inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wnm inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wnm inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wnm inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wnm inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wi_running ? 1 : 0) + ",\"count\":" + String(wi_count) +
                    ",\"errors\":" + String(wi_errors) + "}");
  });
}
