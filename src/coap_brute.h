#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coap_brute: Brute-force CoAP resource paths
static bool cb_running = false;
static TaskHandle_t cb_task = nullptr;
static uint32_t cb_count = 0;
static uint32_t cb_errors = 0;

static void cb_run(void *) {
  cb_count = 0;
  cb_errors = 0;
  while (cb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cb_start(const String &q) {
  if (cb_running)
    return false;
  cb_running = true;
  xTaskCreate(cb_run, "coap_brute", 4096, nullptr, 5, &cb_task);
  return true;
}

static void cb_stop() {
  cb_running = false;
}

static void cb_routes() {
  extern WebServer server;
  server.on("/api/coap brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coap brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coap brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coap brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coap brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cb_running ? 1 : 0) + ",\"count\":" + String(cb_count) +
                    ",\"errors\":" + String(cb_errors) + "}");
  });
}
