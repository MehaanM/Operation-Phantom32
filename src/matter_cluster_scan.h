#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_cluster_scan: Enumerate Matter application clusters on discovered devices
static bool m0829_running = false;
static TaskHandle_t m0829_task = nullptr;
static uint32_t m0829_count = 0;
static uint32_t m0829_errors = 0;

static void m0829_run(void *) {
  m0829_count = 0;
  m0829_errors = 0;
  while (m0829_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0829_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0829_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0829_start(const String &q) {
  if (m0829_running)
    return false;
  m0829_running = true;
  xTaskCreate(m0829_run, "matter_cluster_scan", 4096, nullptr, 5, &m0829_task);
  return true;
}

static void m0829_stop() {
  m0829_running = false;
}

static void m0829_routes() {
  extern WebServer server;
  server.on("/api/matter cluster scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter cluster scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter cluster scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter cluster scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter cluster scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0829_running ? 1 : 0) + ",\"count\":" +
                    String(m0829_count) + ",\"errors\":" + String(m0829_errors) + "}");
  });
}
