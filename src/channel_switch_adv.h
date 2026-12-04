#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_switch_adv: Advanced channel switch injection with configurable count
static bool m0641_running = false;
static TaskHandle_t m0641_task = nullptr;
static uint32_t m0641_count = 0;
static uint32_t m0641_errors = 0;

static void m0641_run(void *) {
  m0641_count = 0;
  m0641_errors = 0;
  while (m0641_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0641_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0641_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0641_start(const String &q) {
  if (m0641_running)
    return false;
  m0641_running = true;
  xTaskCreate(m0641_run, "channel_switch_adv", 4096, nullptr, 5, &m0641_task);
  return true;
}

static void m0641_stop() {
  m0641_running = false;
}

static void m0641_routes() {
  extern WebServer server;
  server.on("/api/channel switch adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel switch adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel switch adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel switch adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel switch adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0641_running ? 1 : 0) + ",\"count\":" +
                    String(m0641_count) + ",\"errors\":" + String(m0641_errors) + "}");
  });
}
