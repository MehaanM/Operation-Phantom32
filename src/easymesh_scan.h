#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// easymesh_scan: Scan for EasyMesh/Multi-AP controller and agents
static bool es_running = false;
static TaskHandle_t es_task = nullptr;
static uint32_t es_count = 0;
static uint32_t es_errors = 0;

static void es_run(void *) {
  es_count = 0;
  es_errors = 0;
  while (es_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    es_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  es_task = nullptr;
  vTaskDelete(nullptr);
}

static bool es_start(const String &q) {
  if (es_running)
    return false;
  es_running = true;
  xTaskCreate(es_run, "easymesh_scan", 4096, nullptr, 5, &es_task);
  return true;
}

static void es_stop() {
  es_running = false;
}

static void es_routes() {
  extern WebServer server;
  server.on("/api/easymesh scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("easymesh scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/easymesh scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("easymesh scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/easymesh scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(es_running ? 1 : 0) + ",\"count\":" + String(es_count) +
                    ",\"errors\":" + String(es_errors) + "}");
  });
}
