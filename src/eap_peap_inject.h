#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_peap_inject: Inject EAP-PEAP frames with crafted TLS payloads
static bool epi1_running = false;
static TaskHandle_t epi1_task = nullptr;
static uint32_t epi1_count = 0;
static uint32_t epi1_errors = 0;

static void epi1_run(void *) {
  epi1_count = 0;
  epi1_errors = 0;
  while (epi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    epi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  epi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool epi1_start(const String &q) {
  if (epi1_running)
    return false;
  epi1_running = true;
  xTaskCreate(epi1_run, "eap_peap_inject", 4096, nullptr, 5, &epi1_task);
  return true;
}

static void epi1_stop() {
  epi1_running = false;
}

static void epi1_routes() {
  extern WebServer server;
  server.on("/api/eap peap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap peap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap peap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap peap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap peap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(epi1_running ? 1 : 0) + ",\"count\":" +
                    String(epi1_count) + ",\"errors\":" + String(epi1_errors) + "}");
  });
}
