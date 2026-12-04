#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_coordinator_spoof: Spoof a Zigbee PAN coordinator
static bool m0848_running = false;
static TaskHandle_t m0848_task = nullptr;
static uint32_t m0848_count = 0;
static uint32_t m0848_errors = 0;

static void m0848_run(void *) {
  m0848_count = 0;
  m0848_errors = 0;
  while (m0848_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0848_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0848_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0848_start(const String &q) {
  if (m0848_running)
    return false;
  m0848_running = true;
  xTaskCreate(m0848_run, "zigbee_coordinator_spoof", 4096, nullptr, 5, &m0848_task);
  return true;
}

static void m0848_stop() {
  m0848_running = false;
}

static void m0848_routes() {
  extern WebServer server;
  server.on("/api/zigbee coordinator spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee coordinator spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee coordinator spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee coordinator spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee coordinator spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0848_running ? 1 : 0) + ",\"count\":" +
                    String(m0848_count) + ",\"errors\":" + String(m0848_errors) + "}");
  });
}
