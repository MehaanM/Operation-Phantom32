#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// phone_fingerprint: Smartphone-specific fingerprinting via 802.11 frame patterns
static bool pf_running = false;
static TaskHandle_t pf_task = nullptr;
static uint32_t pf_count = 0;
static uint32_t pf_errors = 0;

static void pf_run(void *) {
  pf_count = 0;
  pf_errors = 0;
  while (pf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pf_start(const String &q) {
  if (pf_running)
    return false;
  pf_running = true;
  xTaskCreate(pf_run, "phone_fingerprint", 4096, nullptr, 5, &pf_task);
  return true;
}

static void pf_stop() {
  pf_running = false;
}

static void pf_routes() {
  extern WebServer server;
  server.on("/api/phone fingerprint/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("phone fingerprint", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/phone fingerprint/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("phone fingerprint");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/phone fingerprint/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pf_running ? 1 : 0) + ",\"count\":" + String(pf_count) +
                    ",\"errors\":" + String(pf_errors) + "}");
  });
}
