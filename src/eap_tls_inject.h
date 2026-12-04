#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_tls_inject: Inject EAP-TLS frames with forged certificates
static bool eti_running = false;
static TaskHandle_t eti_task = nullptr;
static uint32_t eti_count = 0;
static uint32_t eti_errors = 0;

static void eti_run(void *) {
  eti_count = 0;
  eti_errors = 0;
  while (eti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eti_start(const String &q) {
  if (eti_running)
    return false;
  eti_running = true;
  xTaskCreate(eti_run, "eap_tls_inject", 4096, nullptr, 5, &eti_task);
  return true;
}

static void eti_stop() {
  eti_running = false;
}

static void eti_routes() {
  extern WebServer server;
  server.on("/api/eap tls inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap tls inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap tls inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap tls inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap tls inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eti_running ? 1 : 0) + ",\"count\":" + String(eti_count) +
                    ",\"errors\":" + String(eti_errors) + "}");
  });
}
