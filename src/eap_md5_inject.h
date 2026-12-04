#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_md5_inject: Inject EAP-MD5 challenge/response frames for hash capture
static bool emi1_running = false;
static TaskHandle_t emi1_task = nullptr;
static uint32_t emi1_count = 0;
static uint32_t emi1_errors = 0;

static void emi1_run(void *) {
  emi1_count = 0;
  emi1_errors = 0;
  while (emi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    emi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  emi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool emi1_start(const String &q) {
  if (emi1_running)
    return false;
  emi1_running = true;
  xTaskCreate(emi1_run, "eap_md5_inject", 4096, nullptr, 5, &emi1_task);
  return true;
}

static void emi1_stop() {
  emi1_running = false;
}

static void emi1_routes() {
  extern WebServer server;
  server.on("/api/eap md5 inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap md5 inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap md5 inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap md5 inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap md5 inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(emi1_running ? 1 : 0) + ",\"count\":" +
                    String(emi1_count) + ",\"errors\":" + String(emi1_errors) + "}");
  });
}
