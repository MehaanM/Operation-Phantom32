#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// heatmap_generator: Generate signal strength heatmaps from collected RSSI data
static bool hg_running = false;
static TaskHandle_t hg_task = nullptr;
static uint32_t hg_count = 0;
static uint32_t hg_errors = 0;

static void hg_run(void *) {
  hg_count = 0;
  hg_errors = 0;
  while (hg_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hg_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hg_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hg_start(const String &q) {
  if (hg_running)
    return false;
  hg_running = true;
  xTaskCreate(hg_run, "heatmap_generator", 4096, nullptr, 5, &hg_task);
  return true;
}

static void hg_stop() {
  hg_running = false;
}

static void hg_routes() {
  extern WebServer server;
  server.on("/api/heatmap generator/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("heatmap generator", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/heatmap generator/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("heatmap generator");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/heatmap generator/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hg_running ? 1 : 0) + ",\"count\":" + String(hg_count) +
                    ",\"errors\":" + String(hg_errors) + "}");
  });
}
