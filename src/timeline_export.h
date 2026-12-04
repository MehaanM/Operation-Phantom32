#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// timeline_export: Export network event timeline to JSON/CSV
static bool te_running = false;
static TaskHandle_t te_task = nullptr;
static uint32_t te_count = 0;
static uint32_t te_errors = 0;

static void te_run(void *) {
  te_count = 0;
  te_errors = 0;
  while (te_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    te_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  te_task = nullptr;
  vTaskDelete(nullptr);
}

static bool te_start(const String &q) {
  if (te_running)
    return false;
  te_running = true;
  xTaskCreate(te_run, "timeline_export", 4096, nullptr, 5, &te_task);
  return true;
}

static void te_stop() {
  te_running = false;
}

static void te_routes() {
  extern WebServer server;
  server.on("/api/timeline export/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("timeline export", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/timeline export/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("timeline export");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/timeline export/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(te_running ? 1 : 0) + ",\"count\":" + String(te_count) +
                    ",\"errors\":" + String(te_errors) + "}");
  });
}
