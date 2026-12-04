#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// noise_histogram_inject: Inject noise histogram IE with crafted values
static bool m0651_running = false;
static TaskHandle_t m0651_task = nullptr;
static uint32_t m0651_count = 0;
static uint32_t m0651_errors = 0;

static void m0651_run(void *) {
  m0651_count = 0;
  m0651_errors = 0;
  while (m0651_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0651_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0651_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0651_start(const String &q) {
  if (m0651_running)
    return false;
  m0651_running = true;
  xTaskCreate(m0651_run, "noise_histogram_inject", 4096, nullptr, 5, &m0651_task);
  return true;
}

static void m0651_stop() {
  m0651_running = false;
}

static void m0651_routes() {
  extern WebServer server;
  server.on("/api/noise histogram inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("noise histogram inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/noise histogram inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("noise histogram inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/noise histogram inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0651_running ? 1 : 0) + ",\"count\":" +
                    String(m0651_count) + ",\"errors\":" + String(m0651_errors) + "}");
  });
}
