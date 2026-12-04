#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_pin_extractor: Extract WPS device PIN from M7 message
static bool m0705_running = false;
static TaskHandle_t m0705_task = nullptr;
static uint32_t m0705_count = 0;
static uint32_t m0705_errors = 0;

static void m0705_run(void *) {
  m0705_count = 0;
  m0705_errors = 0;
  while (m0705_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0705_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0705_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0705_start(const String &q) {
  if (m0705_running)
    return false;
  m0705_running = true;
  xTaskCreate(m0705_run, "wps_pin_extractor", 4096, nullptr, 5, &m0705_task);
  return true;
}

static void m0705_stop() {
  m0705_running = false;
}

static void m0705_routes() {
  extern WebServer server;
  server.on("/api/wps pin extractor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps pin extractor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps pin extractor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps pin extractor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps pin extractor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0705_running ? 1 : 0) + ",\"count\":" +
                    String(m0705_count) + ",\"errors\":" + String(m0705_errors) + "}");
  });
}
