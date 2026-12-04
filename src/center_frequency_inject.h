#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// center_frequency_inject: Inject center frequency segment changes
static bool m0648_running = false;
static TaskHandle_t m0648_task = nullptr;
static uint32_t m0648_count = 0;
static uint32_t m0648_errors = 0;

static void m0648_run(void *) {
  m0648_count = 0;
  m0648_errors = 0;
  while (m0648_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0648_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0648_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0648_start(const String &q) {
  if (m0648_running)
    return false;
  m0648_running = true;
  xTaskCreate(m0648_run, "center_frequency_inject", 4096, nullptr, 5, &m0648_task);
  return true;
}

static void m0648_stop() {
  m0648_running = false;
}

static void m0648_routes() {
  extern WebServer server;
  server.on("/api/center frequency inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("center frequency inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/center frequency inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("center frequency inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/center frequency inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0648_running ? 1 : 0) + ",\"count\":" +
                    String(m0648_count) + ",\"errors\":" + String(m0648_errors) + "}");
  });
}
