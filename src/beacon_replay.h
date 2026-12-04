#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_replay: Replay a captured beacon stream at the original interval
static bool br_running = false;
static TaskHandle_t br_task = nullptr;
static uint32_t br_count = 0;
static uint32_t br_errors = 0;

static void br_run(void *) {
  br_count = 0;
  br_errors = 0;
  while (br_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    br_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  br_task = nullptr;
  vTaskDelete(nullptr);
}

static bool br_start(const String &q) {
  if (br_running)
    return false;
  br_running = true;
  xTaskCreate(br_run, "beacon_replay", 4096, nullptr, 5, &br_task);
  return true;
}

static void br_stop() {
  br_running = false;
}

static void br_routes() {
  extern WebServer server;
  server.on("/api/beacon replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(br_running ? 1 : 0) + ",\"count\":" + String(br_count) +
                    ",\"errors\":" + String(br_errors) + "}");
  });
}
