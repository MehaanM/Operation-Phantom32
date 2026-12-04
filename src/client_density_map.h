#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// client_density_map: Map client density across the RF environment
static bool m0898_running = false;
static TaskHandle_t m0898_task = nullptr;
static uint32_t m0898_count = 0;
static uint32_t m0898_errors = 0;

static void m0898_run(void *) {
  m0898_count = 0;
  m0898_errors = 0;
  while (m0898_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0898_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0898_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0898_start(const String &q) {
  if (m0898_running)
    return false;
  m0898_running = true;
  xTaskCreate(m0898_run, "client_density_map", 4096, nullptr, 5, &m0898_task);
  return true;
}

static void m0898_stop() {
  m0898_running = false;
}

static void m0898_routes() {
  extern WebServer server;
  server.on("/api/client density map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("client density map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/client density map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("client density map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/client density map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0898_running ? 1 : 0) + ",\"count\":" +
                    String(m0898_count) + ",\"errors\":" + String(m0898_errors) + "}");
  });
}
