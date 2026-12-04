#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_push_button_inject: Inject WPS push-button configuration trigger frames
static bool m0712_running = false;
static TaskHandle_t m0712_task = nullptr;
static uint32_t m0712_count = 0;
static uint32_t m0712_errors = 0;

static void m0712_run(void *) {
  m0712_count = 0;
  m0712_errors = 0;
  while (m0712_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0712_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0712_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0712_start(const String &q) {
  if (m0712_running)
    return false;
  m0712_running = true;
  xTaskCreate(m0712_run, "wps_push_button_inject", 4096, nullptr, 5, &m0712_task);
  return true;
}

static void m0712_stop() {
  m0712_running = false;
}

static void m0712_routes() {
  extern WebServer server;
  server.on("/api/wps push button inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps push button inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps push button inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps push button inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps push button inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0712_running ? 1 : 0) + ",\"count\":" +
                    String(m0712_count) + ",\"errors\":" + String(m0712_errors) + "}");
  });
}
