#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_attribute_scan: Scan Matter device attribute store for accessible values
static bool m0830_running = false;
static TaskHandle_t m0830_task = nullptr;
static uint32_t m0830_count = 0;
static uint32_t m0830_errors = 0;

static void m0830_run(void *) {
  m0830_count = 0;
  m0830_errors = 0;
  while (m0830_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0830_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0830_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0830_start(const String &q) {
  if (m0830_running)
    return false;
  m0830_running = true;
  xTaskCreate(m0830_run, "matter_attribute_scan", 4096, nullptr, 5, &m0830_task);
  return true;
}

static void m0830_stop() {
  m0830_running = false;
}

static void m0830_routes() {
  extern WebServer server;
  server.on("/api/matter attribute scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter attribute scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter attribute scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter attribute scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter attribute scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0830_running ? 1 : 0) + ",\"count\":" +
                    String(m0830_count) + ",\"errors\":" + String(m0830_errors) + "}");
  });
}
