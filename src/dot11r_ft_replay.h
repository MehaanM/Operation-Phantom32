#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot11r_ft_replay: Replay captured 802.11r FT exchanges
static bool dfr_running = false;
static TaskHandle_t dfr_task = nullptr;
static uint32_t dfr_count = 0;
static uint32_t dfr_errors = 0;

static void dfr_run(void *) {
  dfr_count = 0;
  dfr_errors = 0;
  while (dfr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dfr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dfr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dfr_start(const String &q) {
  if (dfr_running)
    return false;
  dfr_running = true;
  xTaskCreate(dfr_run, "dot11r_ft_replay", 4096, nullptr, 5, &dfr_task);
  return true;
}

static void dfr_stop() {
  dfr_running = false;
}

static void dfr_routes() {
  extern WebServer server;
  server.on("/api/dot11r ft replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot11r ft replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot11r ft replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot11r ft replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot11r ft replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dfr_running ? 1 : 0) + ",\"count\":" + String(dfr_count) +
                    ",\"errors\":" + String(dfr_errors) + "}");
  });
}
