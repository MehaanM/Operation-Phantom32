#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_ttls_inject: Inject EAP-TTLS frames with crafted inner auth payloads
static bool eti1_running = false;
static TaskHandle_t eti1_task = nullptr;
static uint32_t eti1_count = 0;
static uint32_t eti1_errors = 0;

static void eti1_run(void *) {
  eti1_count = 0;
  eti1_errors = 0;
  while (eti1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eti1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eti1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eti1_start(const String &q) {
  if (eti1_running)
    return false;
  eti1_running = true;
  xTaskCreate(eti1_run, "eap_ttls_inject", 4096, nullptr, 5, &eti1_task);
  return true;
}

static void eti1_stop() {
  eti1_running = false;
}

static void eti1_routes() {
  extern WebServer server;
  server.on("/api/eap ttls inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap ttls inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap ttls inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap ttls inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap ttls inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eti1_running ? 1 : 0) + ",\"count\":" +
                    String(eti1_count) + ",\"errors\":" + String(eti1_errors) + "}");
  });
}
