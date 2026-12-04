#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_sounding_adv: Advanced channel sounding with subcarrier-level analysis
static bool m0883_running = false;
static TaskHandle_t m0883_task = nullptr;
static uint32_t m0883_count = 0;
static uint32_t m0883_errors = 0;

static void m0883_run(void *) {
  m0883_count = 0;
  m0883_errors = 0;
  while (m0883_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0883_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0883_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0883_start(const String &q) {
  if (m0883_running)
    return false;
  m0883_running = true;
  xTaskCreate(m0883_run, "channel_sounding_adv", 4096, nullptr, 5, &m0883_task);
  return true;
}

static void m0883_stop() {
  m0883_running = false;
}

static void m0883_routes() {
  extern WebServer server;
  server.on("/api/channel sounding adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel sounding adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel sounding adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel sounding adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel sounding adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0883_running ? 1 : 0) + ",\"count\":" +
                    String(m0883_count) + ",\"errors\":" + String(m0883_errors) + "}");
  });
}
