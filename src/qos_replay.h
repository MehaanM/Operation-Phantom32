#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// qos_replay: Replay captured QoS data exchanges
static bool qr_running = false;
static TaskHandle_t qr_task = nullptr;
static uint32_t qr_count = 0;
static uint32_t qr_errors = 0;

static void qr_run(void *) {
  qr_count = 0;
  qr_errors = 0;
  while (qr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    qr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  qr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool qr_start(const String &q) {
  if (qr_running)
    return false;
  qr_running = true;
  xTaskCreate(qr_run, "qos_replay", 4096, nullptr, 5, &qr_task);
  return true;
}

static void qr_stop() {
  qr_running = false;
}

static void qr_routes() {
  extern WebServer server;
  server.on("/api/qos replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("qos replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/qos replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("qos replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(qr_running ? 1 : 0) + ",\"count\":" + String(qr_count) +
                    ",\"errors\":" + String(qr_errors) + "}");
  });
}
