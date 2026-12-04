#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_client_map: Map all clients associated to each AP
static bool m0697_running = false;
static TaskHandle_t m0697_task = nullptr;
static uint32_t m0697_count = 0;
static uint32_t m0697_errors = 0;

static void m0697_run(void *) {
  m0697_count = 0;
  m0697_errors = 0;
  while (m0697_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0697_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0697_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0697_start(const String &q) {
  if (m0697_running)
    return false;
  m0697_running = true;
  xTaskCreate(m0697_run, "ap_client_map", 4096, nullptr, 5, &m0697_task);
  return true;
}

static void m0697_stop() {
  m0697_running = false;
}

static void m0697_routes() {
  extern WebServer server;
  server.on("/api/ap client map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap client map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap client map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap client map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap client map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0697_running ? 1 : 0) + ",\"count\":" +
                    String(m0697_count) + ",\"errors\":" + String(m0697_errors) + "}");
  });
}
