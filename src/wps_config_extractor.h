#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_config_extractor: Extract WiFi credentials from WPS M8 message
static bool m0706_running = false;
static TaskHandle_t m0706_task = nullptr;
static uint32_t m0706_count = 0;
static uint32_t m0706_errors = 0;

static void m0706_run(void *) {
  m0706_count = 0;
  m0706_errors = 0;
  while (m0706_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0706_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0706_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0706_start(const String &q) {
  if (m0706_running)
    return false;
  m0706_running = true;
  xTaskCreate(m0706_run, "wps_config_extractor", 4096, nullptr, 5, &m0706_task);
  return true;
}

static void m0706_stop() {
  m0706_running = false;
}

static void m0706_routes() {
  extern WebServer server;
  server.on("/api/wps config extractor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps config extractor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps config extractor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps config extractor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps config extractor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0706_running ? 1 : 0) + ",\"count\":" +
                    String(m0706_count) + ",\"errors\":" + String(m0706_errors) + "}");
  });
}
