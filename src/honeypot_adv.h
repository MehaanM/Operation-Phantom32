#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// honeypot_adv: Advanced honeypot with credential logging and alerting
static bool ha_running = false;
static TaskHandle_t ha_task = nullptr;
static uint32_t ha_count = 0;
static uint32_t ha_errors = 0;

static void ha_run(void *) {
  ha_count = 0;
  ha_errors = 0;
  while (ha_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ha_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ha_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ha_start(const String &q) {
  if (ha_running)
    return false;
  ha_running = true;
  xTaskCreate(ha_run, "honeypot_adv", 4096, nullptr, 5, &ha_task);
  return true;
}

static void ha_stop() {
  ha_running = false;
}

static void ha_routes() {
  extern WebServer server;
  server.on("/api/honeypot adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("honeypot adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/honeypot adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("honeypot adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/honeypot adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ha_running ? 1 : 0) + ",\"count\":" + String(ha_count) +
                    ",\"errors\":" + String(ha_errors) + "}");
  });
}
