#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// risk_score_ap: Per-AP risk scoring based on configuration and behaviour
static bool rsa_running = false;
static TaskHandle_t rsa_task = nullptr;
static uint32_t rsa_count = 0;
static uint32_t rsa_errors = 0;

static void rsa_run(void *) {
  rsa_count = 0;
  rsa_errors = 0;
  while (rsa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rsa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rsa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rsa_start(const String &q) {
  if (rsa_running)
    return false;
  rsa_running = true;
  xTaskCreate(rsa_run, "risk_score_ap", 4096, nullptr, 5, &rsa_task);
  return true;
}

static void rsa_stop() {
  rsa_running = false;
}

static void rsa_routes() {
  extern WebServer server;
  server.on("/api/risk score ap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("risk score ap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/risk score ap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("risk score ap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/risk score ap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rsa_running ? 1 : 0) + ",\"count\":" + String(rsa_count) +
                    ",\"errors\":" + String(rsa_errors) + "}");
  });
}
