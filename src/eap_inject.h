#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_inject: Inject standalone EAP frames outside 802.1X context
static bool c3_018_running = false;
static TaskHandle_t c3_018_task = nullptr;
static uint32_t c3_018_count = 0;
static uint32_t c3_018_errors = 0;

static void c3_018_run(void *) {
  c3_018_count = 0;
  c3_018_errors = 0;
  while (c3_018_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_018_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_018_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_018_start(const String &q) {
  if (c3_018_running)
    return false;
  c3_018_running = true;
  xTaskCreate(c3_018_run, "eap_inject", 4096, nullptr, 5, &c3_018_task);
  return true;
}

static void c3_018_stop() {
  c3_018_running = false;
}

static void c3_018_routes() {
  extern WebServer server;
  server.on("/api/eap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_018_running ? 1 : 0) + ",\"count\":" +
                    String(c3_018_count) + ",\"errors\":" + String(c3_018_errors) + "}");
  });
}
