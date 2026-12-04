#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot1x_bypass: Inject frames to bypass 802.1X port authentication
static bool db1_running = false;
static TaskHandle_t db1_task = nullptr;
static uint32_t db1_count = 0;
static uint32_t db1_errors = 0;

static void db1_run(void *) {
  db1_count = 0;
  db1_errors = 0;
  while (db1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    db1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  db1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool db1_start(const String &q) {
  if (db1_running)
    return false;
  db1_running = true;
  xTaskCreate(db1_run, "dot1x_bypass", 4096, nullptr, 5, &db1_task);
  return true;
}

static void db1_stop() {
  db1_running = false;
}

static void db1_routes() {
  extern WebServer server;
  server.on("/api/dot1x bypass/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot1x bypass", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot1x bypass/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot1x bypass");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot1x bypass/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(db1_running ? 1 : 0) + ",\"count\":" + String(db1_count) +
                    ",\"errors\":" + String(db1_errors) + "}");
  });
}
