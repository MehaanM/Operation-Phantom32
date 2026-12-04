#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coap_sniffer: Passive CoAP traffic sniffer
static bool cs_running = false;
static TaskHandle_t cs_task = nullptr;
static uint32_t cs_count = 0;
static uint32_t cs_errors = 0;

static void cs_run(void *) {
  cs_count = 0;
  cs_errors = 0;
  while (cs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cs_start(const String &q) {
  if (cs_running)
    return false;
  cs_running = true;
  xTaskCreate(cs_run, "coap_sniffer", 4096, nullptr, 5, &cs_task);
  return true;
}

static void cs_stop() {
  cs_running = false;
}

static void cs_routes() {
  extern WebServer server;
  server.on("/api/coap sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coap sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coap sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coap sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coap sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cs_running ? 1 : 0) + ",\"count\":" + String(cs_count) +
                    ",\"errors\":" + String(cs_errors) + "}");
  });
}
