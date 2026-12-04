#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coap_inject: Inject CoAP request frames to target resources
static bool ci2_running = false;
static TaskHandle_t ci2_task = nullptr;
static uint32_t ci2_count = 0;
static uint32_t ci2_errors = 0;

static void ci2_run(void *) {
  ci2_count = 0;
  ci2_errors = 0;
  while (ci2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ci2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ci2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ci2_start(const String &q) {
  if (ci2_running)
    return false;
  ci2_running = true;
  xTaskCreate(ci2_run, "coap_inject", 4096, nullptr, 5, &ci2_task);
  return true;
}

static void ci2_stop() {
  ci2_running = false;
}

static void ci2_routes() {
  extern WebServer server;
  server.on("/api/coap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ci2_running ? 1 : 0) + ",\"count\":" + String(ci2_count) +
                    ",\"errors\":" + String(ci2_errors) + "}");
  });
}
