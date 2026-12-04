#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// risk_score_sta: Per-station risk scoring based on behaviour patterns
static bool rss_running = false;
static TaskHandle_t rss_task = nullptr;
static uint32_t rss_count = 0;
static uint32_t rss_errors = 0;

static void rss_run(void *) {
  rss_count = 0;
  rss_errors = 0;
  while (rss_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rss_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rss_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rss_start(const String &q) {
  if (rss_running)
    return false;
  rss_running = true;
  xTaskCreate(rss_run, "risk_score_sta", 4096, nullptr, 5, &rss_task);
  return true;
}

static void rss_stop() {
  rss_running = false;
}

static void rss_routes() {
  extern WebServer server;
  server.on("/api/risk score sta/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("risk score sta", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/risk score sta/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("risk score sta");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/risk score sta/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rss_running ? 1 : 0) + ",\"count\":" + String(rss_count) +
                    ",\"errors\":" + String(rss_errors) + "}");
  });
}
