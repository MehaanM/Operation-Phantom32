#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// packet_loss_map: Map packet loss rates per AP and channel
static bool m0892_running = false;
static TaskHandle_t m0892_task = nullptr;
static uint32_t m0892_count = 0;
static uint32_t m0892_errors = 0;

static void m0892_run(void *) {
  m0892_count = 0;
  m0892_errors = 0;
  while (m0892_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0892_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0892_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0892_start(const String &q) {
  if (m0892_running)
    return false;
  m0892_running = true;
  xTaskCreate(m0892_run, "packet_loss_map", 4096, nullptr, 5, &m0892_task);
  return true;
}

static void m0892_stop() {
  m0892_running = false;
}

static void m0892_routes() {
  extern WebServer server;
  server.on("/api/packet loss map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("packet loss map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/packet loss map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("packet loss map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/packet loss map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0892_running ? 1 : 0) + ",\"count\":" +
                    String(m0892_count) + ",\"errors\":" + String(m0892_errors) + "}");
  });
}
