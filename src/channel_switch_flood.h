#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_switch_flood: Flood channel with rapid CSA announcements
static bool m0642_running = false;
static TaskHandle_t m0642_task = nullptr;
static uint32_t m0642_count = 0;
static uint32_t m0642_errors = 0;

static void m0642_run(void *) {
  m0642_count = 0;
  m0642_errors = 0;
  while (m0642_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0642_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0642_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0642_start(const String &q) {
  if (m0642_running)
    return false;
  m0642_running = true;
  xTaskCreate(m0642_run, "channel_switch_flood", 4096, nullptr, 5, &m0642_task);
  return true;
}

static void m0642_stop() {
  m0642_running = false;
}

static void m0642_routes() {
  extern WebServer server;
  server.on("/api/channel switch flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel switch flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel switch flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel switch flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel switch flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0642_running ? 1 : 0) + ",\"count\":" +
                    String(m0642_count) + ",\"errors\":" + String(m0642_errors) + "}");
  });
}
