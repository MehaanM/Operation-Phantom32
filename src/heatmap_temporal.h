#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// heatmap_temporal: Temporal signal heatmap showing changes over time
static bool ht_running = false;
static TaskHandle_t ht_task = nullptr;
static uint32_t ht_count = 0;
static uint32_t ht_errors = 0;

static void ht_run(void *) {
  ht_count = 0;
  ht_errors = 0;
  while (ht_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ht_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ht_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ht_start(const String &q) {
  if (ht_running)
    return false;
  ht_running = true;
  xTaskCreate(ht_run, "heatmap_temporal", 4096, nullptr, 5, &ht_task);
  return true;
}

static void ht_stop() {
  ht_running = false;
}

static void ht_routes() {
  extern WebServer server;
  server.on("/api/heatmap temporal/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("heatmap temporal", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/heatmap temporal/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("heatmap temporal");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/heatmap temporal/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ht_running ? 1 : 0) + ",\"count\":" + String(ht_count) +
                    ",\"errors\":" + String(ht_errors) + "}");
  });
}
