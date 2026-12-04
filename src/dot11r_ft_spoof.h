#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot11r_ft_spoof: Spoof 802.11r Fast Transition over DS action frames
static bool dfs_running = false;
static TaskHandle_t dfs_task = nullptr;
static uint32_t dfs_count = 0;
static uint32_t dfs_errors = 0;

static void dfs_run(void *) {
  dfs_count = 0;
  dfs_errors = 0;
  while (dfs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dfs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dfs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dfs_start(const String &q) {
  if (dfs_running)
    return false;
  dfs_running = true;
  xTaskCreate(dfs_run, "dot11r_ft_spoof", 4096, nullptr, 5, &dfs_task);
  return true;
}

static void dfs_stop() {
  dfs_running = false;
}

static void dfs_routes() {
  extern WebServer server;
  server.on("/api/dot11r ft spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot11r ft spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot11r ft spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot11r ft spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot11r ft spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dfs_running ? 1 : 0) + ",\"count\":" + String(dfs_count) +
                    ",\"errors\":" + String(dfs_errors) + "}");
  });
}
