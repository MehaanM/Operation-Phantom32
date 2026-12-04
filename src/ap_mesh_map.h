#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_mesh_map: Map AP mesh relationships including backhaul links
static bool m0738_running = false;
static TaskHandle_t m0738_task = nullptr;
static uint32_t m0738_count = 0;
static uint32_t m0738_errors = 0;

static void m0738_run(void *) {
  m0738_count = 0;
  m0738_errors = 0;
  while (m0738_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0738_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0738_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0738_start(const String &q) {
  if (m0738_running)
    return false;
  m0738_running = true;
  xTaskCreate(m0738_run, "ap_mesh_map", 4096, nullptr, 5, &m0738_task);
  return true;
}

static void m0738_stop() {
  m0738_running = false;
}

static void m0738_routes() {
  extern WebServer server;
  server.on("/api/ap mesh map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap mesh map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap mesh map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap mesh map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap mesh map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0738_running ? 1 : 0) + ",\"count\":" +
                    String(m0738_count) + ",\"errors\":" + String(m0738_errors) + "}");
  });
}
