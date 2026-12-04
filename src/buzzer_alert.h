#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// buzzer_alert: Piezo buzzer alert driver for threat notifications
static bool ba1_running = false;
static TaskHandle_t ba1_task = nullptr;
static uint32_t ba1_count = 0;
static uint32_t ba1_errors = 0;

static void ba1_run(void *) {
  ba1_count = 0;
  ba1_errors = 0;
  while (ba1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ba1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ba1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ba1_start(const String &q) {
  if (ba1_running)
    return false;
  ba1_running = true;
  xTaskCreate(ba1_run, "buzzer_alert", 4096, nullptr, 5, &ba1_task);
  return true;
}

static void ba1_stop() {
  ba1_running = false;
}

static void ba1_routes() {
  extern WebServer server;
  server.on("/api/buzzer alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("buzzer alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/buzzer alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("buzzer alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/buzzer alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ba1_running ? 1 : 0) + ",\"count\":" + String(ba1_count) +
                    ",\"errors\":" + String(ba1_errors) + "}");
  });
}
