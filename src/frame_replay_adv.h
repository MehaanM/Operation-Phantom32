#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_replay_adv: Advanced frame replay with configurable delay and count
static bool m0745_running = false;
static TaskHandle_t m0745_task = nullptr;
static uint32_t m0745_count = 0;
static uint32_t m0745_errors = 0;

static void m0745_run(void *) {
  m0745_count = 0;
  m0745_errors = 0;
  while (m0745_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0745_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0745_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0745_start(const String &q) {
  if (m0745_running)
    return false;
  m0745_running = true;
  xTaskCreate(m0745_run, "frame_replay_adv", 4096, nullptr, 5, &m0745_task);
  return true;
}

static void m0745_stop() {
  m0745_running = false;
}

static void m0745_routes() {
  extern WebServer server;
  server.on("/api/frame replay adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame replay adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame replay adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame replay adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame replay adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0745_running ? 1 : 0) + ",\"count\":" +
                    String(m0745_count) + ",\"errors\":" + String(m0745_errors) + "}");
  });
}
