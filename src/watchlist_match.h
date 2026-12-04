#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// watchlist_match: Alert when observed MACs match a configured watchlist
static bool wm_running = false;
static TaskHandle_t wm_task = nullptr;
static uint32_t wm_count = 0;
static uint32_t wm_errors = 0;

static void wm_run(void *) {
  wm_count = 0;
  wm_errors = 0;
  while (wm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wm_start(const String &q) {
  if (wm_running)
    return false;
  wm_running = true;
  xTaskCreate(wm_run, "watchlist_match", 4096, nullptr, 5, &wm_task);
  return true;
}

static void wm_stop() {
  wm_running = false;
}

static void wm_routes() {
  extern WebServer server;
  server.on("/api/watchlist match/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("watchlist match", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/watchlist match/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("watchlist match");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/watchlist match/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wm_running ? 1 : 0) + ",\"count\":" + String(wm_count) +
                    ",\"errors\":" + String(wm_errors) + "}");
  });
}
