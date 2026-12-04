#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_fast_inject: Inject EAP-FAST frames with crafted PAC tokens
static bool efi_running = false;
static TaskHandle_t efi_task = nullptr;
static uint32_t efi_count = 0;
static uint32_t efi_errors = 0;

static void efi_run(void *) {
  efi_count = 0;
  efi_errors = 0;
  while (efi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    efi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  efi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool efi_start(const String &q) {
  if (efi_running)
    return false;
  efi_running = true;
  xTaskCreate(efi_run, "eap_fast_inject", 4096, nullptr, 5, &efi_task);
  return true;
}

static void efi_stop() {
  efi_running = false;
}

static void efi_routes() {
  extern WebServer server;
  server.on("/api/eap fast inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap fast inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap fast inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap fast inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap fast inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(efi_running ? 1 : 0) + ",\"count\":" + String(efi_count) +
                    ",\"errors\":" + String(efi_errors) + "}");
  });
}
