#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ndp_replay: Replay captured NDP streams
static bool nr_running = false;
static TaskHandle_t nr_task = nullptr;
static uint32_t nr_count = 0;
static uint32_t nr_errors = 0;

static void nr_run(void *) {
  nr_count = 0;
  nr_errors = 0;
  while (nr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nr_start(const String &q) {
  if (nr_running)
    return false;
  nr_running = true;
  xTaskCreate(nr_run, "ndp_replay", 4096, nullptr, 5, &nr_task);
  return true;
}

static void nr_stop() {
  nr_running = false;
}

static void nr_routes() {
  extern WebServer server;
  server.on("/api/ndp replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ndp replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ndp replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ndp replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ndp replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nr_running ? 1 : 0) + ",\"count\":" + String(nr_count) +
                    ",\"errors\":" + String(nr_errors) + "}");
  });
}
