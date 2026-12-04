#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dot1x_replay: Replay 802.1X EAPOL authentication sessions
static bool dr3_running = false;
static TaskHandle_t dr3_task = nullptr;
static uint32_t dr3_count = 0;
static uint32_t dr3_errors = 0;

static void dr3_run(void *) {
  dr3_count = 0;
  dr3_errors = 0;
  while (dr3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dr3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dr3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dr3_start(const String &q) {
  if (dr3_running)
    return false;
  dr3_running = true;
  xTaskCreate(dr3_run, "dot1x_replay", 4096, nullptr, 5, &dr3_task);
  return true;
}

static void dr3_stop() {
  dr3_running = false;
}

static void dr3_routes() {
  extern WebServer server;
  server.on("/api/dot1x replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dot1x replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dot1x replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dot1x replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dot1x replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dr3_running ? 1 : 0) + ",\"count\":" + String(dr3_count) +
                    ",\"errors\":" + String(dr3_errors) + "}");
  });
}
