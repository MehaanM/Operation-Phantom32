#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enterprise_eap_brute: Brute-force enterprise EAP authentication credentials
static bool eeb_running = false;
static TaskHandle_t eeb_task = nullptr;
static uint32_t eeb_count = 0;
static uint32_t eeb_errors = 0;

static void eeb_run(void *) {
  eeb_count = 0;
  eeb_errors = 0;
  while (eeb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eeb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eeb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eeb_start(const String &q) {
  if (eeb_running)
    return false;
  eeb_running = true;
  xTaskCreate(eeb_run, "enterprise_eap_brute", 4096, nullptr, 5, &eeb_task);
  return true;
}

static void eeb_stop() {
  eeb_running = false;
}

static void eeb_routes() {
  extern WebServer server;
  server.on("/api/enterprise eap brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enterprise eap brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enterprise eap brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enterprise eap brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enterprise eap brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eeb_running ? 1 : 0) + ",\"count\":" + String(eeb_count) +
                    ",\"errors\":" + String(eeb_errors) + "}");
  });
}
