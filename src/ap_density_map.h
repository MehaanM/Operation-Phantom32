#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_density_map: Map AP density across the RF environment
static bool m0897_running = false;
static TaskHandle_t m0897_task = nullptr;
static uint32_t m0897_count = 0;
static uint32_t m0897_errors = 0;

static void m0897_run(void *) {
  m0897_count = 0;
  m0897_errors = 0;
  while (m0897_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0897_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0897_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0897_start(const String &q) {
  if (m0897_running)
    return false;
  m0897_running = true;
  xTaskCreate(m0897_run, "ap_density_map", 4096, nullptr, 5, &m0897_task);
  return true;
}

static void m0897_stop() {
  m0897_running = false;
}

static void m0897_routes() {
  extern WebServer server;
  server.on("/api/ap density map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap density map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap density map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap density map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap density map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0897_running ? 1 : 0) + ",\"count\":" +
                    String(m0897_count) + ",\"errors\":" + String(m0897_errors) + "}");
  });
}
