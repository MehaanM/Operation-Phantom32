#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_sniffer: Passive Z-Wave traffic sniffer
static bool m0862_running = false;
static TaskHandle_t m0862_task = nullptr;
static uint32_t m0862_count = 0;
static uint32_t m0862_errors = 0;

static void m0862_run(void *) {
  m0862_count = 0;
  m0862_errors = 0;
  while (m0862_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0862_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0862_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0862_start(const String &q) {
  if (m0862_running)
    return false;
  m0862_running = true;
  xTaskCreate(m0862_run, "zwave_sniffer", 4096, nullptr, 5, &m0862_task);
  return true;
}

static void m0862_stop() {
  m0862_running = false;
}

static void m0862_routes() {
  extern WebServer server;
  server.on("/api/zwave sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0862_running ? 1 : 0) + ",\"count\":" +
                    String(m0862_count) + ",\"errors\":" + String(m0862_errors) + "}");
  });
}
