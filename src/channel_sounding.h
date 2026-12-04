#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_sounding: Channel sounding using NDP frames
static bool cs2_running = false;
static TaskHandle_t cs2_task = nullptr;
static uint32_t cs2_count = 0;
static uint32_t cs2_errors = 0;

static void cs2_run(void *) {
  cs2_count = 0;
  cs2_errors = 0;
  while (cs2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cs2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cs2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cs2_start(const String &q) {
  if (cs2_running)
    return false;
  cs2_running = true;
  xTaskCreate(cs2_run, "channel_sounding", 4096, nullptr, 5, &cs2_task);
  return true;
}

static void cs2_stop() {
  cs2_running = false;
}

static void cs2_routes() {
  extern WebServer server;
  server.on("/api/channel sounding/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel sounding", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel sounding/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel sounding");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel sounding/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cs2_running ? 1 : 0) + ",\"count\":" + String(cs2_count) +
                    ",\"errors\":" + String(cs2_errors) + "}");
  });
}
