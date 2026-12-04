#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// honeypot_enterprise: Enterprise-grade honeypot mimicking 802.1X infrastructure
static bool he1_running = false;
static TaskHandle_t he1_task = nullptr;
static uint32_t he1_count = 0;
static uint32_t he1_errors = 0;

static void he1_run(void *) {
  he1_count = 0;
  he1_errors = 0;
  while (he1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    he1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  he1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool he1_start(const String &q) {
  if (he1_running)
    return false;
  he1_running = true;
  xTaskCreate(he1_run, "honeypot_enterprise", 4096, nullptr, 5, &he1_task);
  return true;
}

static void he1_stop() {
  he1_running = false;
}

static void he1_routes() {
  extern WebServer server;
  server.on("/api/honeypot enterprise/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("honeypot enterprise", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/honeypot enterprise/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("honeypot enterprise");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/honeypot enterprise/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(he1_running ? 1 : 0) + ",\"count\":" + String(he1_count) +
                    ",\"errors\":" + String(he1_errors) + "}");
  });
}
