#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_disassoc_inject: Inject Zigbee disassociation notification frames
static bool m0845_running = false;
static TaskHandle_t m0845_task = nullptr;
static uint32_t m0845_count = 0;
static uint32_t m0845_errors = 0;

static void m0845_run(void *) {
  m0845_count = 0;
  m0845_errors = 0;
  while (m0845_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0845_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0845_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0845_start(const String &q) {
  if (m0845_running)
    return false;
  m0845_running = true;
  xTaskCreate(m0845_run, "zigbee_disassoc_inject", 4096, nullptr, 5, &m0845_task);
  return true;
}

static void m0845_stop() {
  m0845_running = false;
}

static void m0845_routes() {
  extern WebServer server;
  server.on("/api/zigbee disassoc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee disassoc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee disassoc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee disassoc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee disassoc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0845_running ? 1 : 0) + ",\"count\":" +
                    String(m0845_count) + ",\"errors\":" + String(m0845_errors) + "}");
  });
}
