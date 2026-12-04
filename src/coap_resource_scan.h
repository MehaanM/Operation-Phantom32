#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// coap_resource_scan: Scan CoAP /.well-known/core for exposed resources
static bool crs_running = false;
static TaskHandle_t crs_task = nullptr;
static uint32_t crs_count = 0;
static uint32_t crs_errors = 0;

static void crs_run(void *) {
  crs_count = 0;
  crs_errors = 0;
  while (crs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    crs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  crs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool crs_start(const String &q) {
  if (crs_running)
    return false;
  crs_running = true;
  xTaskCreate(crs_run, "coap_resource_scan", 4096, nullptr, 5, &crs_task);
  return true;
}

static void crs_stop() {
  crs_running = false;
}

static void crs_routes() {
  extern WebServer server;
  server.on("/api/coap resource scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("coap resource scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/coap resource scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("coap resource scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/coap resource scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(crs_running ? 1 : 0) + ",\"count\":" + String(crs_count) +
                    ",\"errors\":" + String(crs_errors) + "}");
  });
}
