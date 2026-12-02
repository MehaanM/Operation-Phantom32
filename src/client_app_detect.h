#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// client_app_detect: Detect client applications from SSID probe history
static bool m0786_running = false;
static TaskHandle_t m0786_task = nullptr;
static uint32_t m0786_count = 0;
static uint32_t m0786_errors = 0;

static void m0786_run(void *) {
  m0786_count = 0;
  m0786_errors = 0;
  while (m0786_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0786_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0786_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0786_start(const String &q) {
  if (m0786_running)
    return false;
  m0786_running = true;
  xTaskCreate(m0786_run, "client_app_detect", 4096, nullptr, 5, &m0786_task);
  return true;
}

static void m0786_stop() {
  m0786_running = false;
}

static void m0786_routes() {
  extern WebServer server;
  server.on("/api/client app detect/start", HTTP_POST, []() {
    bool ok = tool_start("client app detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/client app detect/stop", HTTP_POST, []() {
    tool_stop("client app detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/client app detect/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(m0786_running ? 1 : 0) + ",\"count\":" +
                    String(m0786_count) + ",\"errors\":" + String(m0786_errors) + "}");
  });
}
