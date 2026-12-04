#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_touchlink_inject: Inject Zigbee TouchLink commissioning frames
static bool m0853_running = false;
static TaskHandle_t m0853_task = nullptr;
static uint32_t m0853_count = 0;
static uint32_t m0853_errors = 0;

static void m0853_run(void *) {
  m0853_count = 0;
  m0853_errors = 0;
  while (m0853_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0853_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0853_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0853_start(const String &q) {
  if (m0853_running)
    return false;
  m0853_running = true;
  xTaskCreate(m0853_run, "zigbee_touchlink_inject", 4096, nullptr, 5, &m0853_task);
  return true;
}

static void m0853_stop() {
  m0853_running = false;
}

static void m0853_routes() {
  extern WebServer server;
  server.on("/api/zigbee touchlink inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee touchlink inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee touchlink inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee touchlink inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee touchlink inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0853_running ? 1 : 0) + ",\"count\":" +
                    String(m0853_count) + ",\"errors\":" + String(m0853_errors) + "}");
  });
}
