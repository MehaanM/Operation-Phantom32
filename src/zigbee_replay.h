#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_replay: Replay captured Zigbee frame sequences
static bool m0837_running = false;
static TaskHandle_t m0837_task = nullptr;
static uint32_t m0837_count = 0;
static uint32_t m0837_errors = 0;

static void m0837_run(void *) {
  m0837_count = 0;
  m0837_errors = 0;
  while (m0837_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0837_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0837_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0837_start(const String &q) {
  if (m0837_running)
    return false;
  m0837_running = true;
  xTaskCreate(m0837_run, "zigbee_replay", 4096, nullptr, 5, &m0837_task);
  return true;
}

static void m0837_stop() {
  m0837_running = false;
}

static void m0837_routes() {
  extern WebServer server;
  server.on("/api/zigbee replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0837_running ? 1 : 0) + ",\"count\":" +
                    String(m0837_count) + ",\"errors\":" + String(m0837_errors) + "}");
  });
}
