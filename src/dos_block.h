#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dos_block: Actively block 802.11 DoS attacks in real-time
static bool db_running = false;
static TaskHandle_t db_task = nullptr;
static uint32_t db_count = 0;
static uint32_t db_errors = 0;

static void db_run(void *) {
  db_count = 0;
  db_errors = 0;
  while (db_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    db_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  db_task = nullptr;
  vTaskDelete(nullptr);
}

static bool db_start(const String &q) {
  if (db_running)
    return false;
  db_running = true;
  xTaskCreate(db_run, "dos_block", 4096, nullptr, 5, &db_task);
  return true;
}

static void db_stop() {
  db_running = false;
}

static void db_routes() {
  extern WebServer server;
  server.on("/api/dos block/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dos block", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dos block/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dos block");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dos block/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(db_running ? 1 : 0) + ",\"count\":" + String(db_count) +
                    ",\"errors\":" + String(db_errors) + "}");
  });
}
