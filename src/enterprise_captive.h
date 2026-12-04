#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enterprise_captive: Enterprise-branded captive portal for credential phishing
static bool ec_running = false;
static TaskHandle_t ec_task = nullptr;
static uint32_t ec_count = 0;
static uint32_t ec_errors = 0;

static void ec_run(void *) {
  ec_count = 0;
  ec_errors = 0;
  while (ec_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ec_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ec_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ec_start(const String &q) {
  if (ec_running)
    return false;
  ec_running = true;
  xTaskCreate(ec_run, "enterprise_captive", 4096, nullptr, 5, &ec_task);
  return true;
}

static void ec_stop() {
  ec_running = false;
}

static void ec_routes() {
  extern WebServer server;
  server.on("/api/enterprise captive/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enterprise captive", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enterprise captive/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enterprise captive");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enterprise captive/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ec_running ? 1 : 0) + ",\"count\":" + String(ec_count) +
                    ",\"errors\":" + String(ec_errors) + "}");
  });
}
