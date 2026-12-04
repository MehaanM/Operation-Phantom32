#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_sniffer: Passive Matter protocol traffic sniffer
static bool m0827_running = false;
static TaskHandle_t m0827_task = nullptr;
static uint32_t m0827_count = 0;
static uint32_t m0827_errors = 0;

static void m0827_run(void *) {
  m0827_count = 0;
  m0827_errors = 0;
  while (m0827_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0827_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0827_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0827_start(const String &q) {
  if (m0827_running)
    return false;
  m0827_running = true;
  xTaskCreate(m0827_run, "matter_sniffer", 4096, nullptr, 5, &m0827_task);
  return true;
}

static void m0827_stop() {
  m0827_running = false;
}

static void m0827_routes() {
  extern WebServer server;
  server.on("/api/matter sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0827_running ? 1 : 0) + ",\"count\":" +
                    String(m0827_count) + ",\"errors\":" + String(m0827_errors) + "}");
  });
}
