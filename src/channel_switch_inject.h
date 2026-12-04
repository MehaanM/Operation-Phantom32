#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_switch_inject: Inject Channel Switch Announcement to force channel moves
static bool csi_running = false;
static TaskHandle_t csi_task = nullptr;
static uint32_t csi_count = 0;
static uint32_t csi_errors = 0;

static void csi_run(void *) {
  csi_count = 0;
  csi_errors = 0;
  while (csi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    csi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  csi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool csi_start(const String &q) {
  if (csi_running)
    return false;
  csi_running = true;
  xTaskCreate(csi_run, "channel_switch_inject", 4096, nullptr, 5, &csi_task);
  return true;
}

static void csi_stop() {
  csi_running = false;
}

static void csi_routes() {
  extern WebServer server;
  server.on("/api/channel switch inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel switch inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel switch inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel switch inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel switch inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(csi_running ? 1 : 0) + ",\"count\":" + String(csi_count) +
                    ",\"errors\":" + String(csi_errors) + "}");
  });
}
