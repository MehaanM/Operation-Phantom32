#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// net_map_live: Live-updating network map streamed over serial
static bool m0731_running = false;
static TaskHandle_t m0731_task = nullptr;
static uint32_t m0731_count = 0;
static uint32_t m0731_errors = 0;

static void m0731_run(void *) {
  m0731_count = 0;
  m0731_errors = 0;
  while (m0731_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0731_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0731_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0731_start(const String &q) {
  if (m0731_running)
    return false;
  m0731_running = true;
  xTaskCreate(m0731_run, "net_map_live", 4096, nullptr, 5, &m0731_task);
  return true;
}

static void m0731_stop() {
  m0731_running = false;
}

static void m0731_routes() {
  extern WebServer server;
  server.on("/api/net map live/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("net map live", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/net map live/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("net map live");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/net map live/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0731_running ? 1 : 0) + ",\"count\":" +
                    String(m0731_count) + ",\"errors\":" + String(m0731_errors) + "}");
  });
}
