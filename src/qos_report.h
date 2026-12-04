#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// qos_report: Generate QoS compliance report for monitored networks
static bool qr1_running = false;
static TaskHandle_t qr1_task = nullptr;
static uint32_t qr1_count = 0;
static uint32_t qr1_errors = 0;

static void qr1_run(void *) {
  qr1_count = 0;
  qr1_errors = 0;
  while (qr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    qr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  qr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool qr1_start(const String &q) {
  if (qr1_running)
    return false;
  qr1_running = true;
  xTaskCreate(qr1_run, "qos_report", 4096, nullptr, 5, &qr1_task);
  return true;
}

static void qr1_stop() {
  qr1_running = false;
}

static void qr1_routes() {
  extern WebServer server;
  server.on("/api/qos report/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("qos report", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/qos report/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("qos report");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos report/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(qr1_running ? 1 : 0) + ",\"count\":" + String(qr1_count) +
                    ",\"errors\":" + String(qr1_errors) + "}");
  });
}
