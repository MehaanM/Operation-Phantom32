#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa3_downgrade_inject: Inject frames to force WPA3 APs to downgrade to WPA2
static bool m0811_running = false;
static TaskHandle_t m0811_task = nullptr;
static uint32_t m0811_count = 0;
static uint32_t m0811_errors = 0;

static void m0811_run(void *) {
  m0811_count = 0;
  m0811_errors = 0;
  while (m0811_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0811_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0811_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0811_start(const String &q) {
  if (m0811_running)
    return false;
  m0811_running = true;
  xTaskCreate(m0811_run, "wpa3_downgrade_inject", 4096, nullptr, 5, &m0811_task);
  return true;
}

static void m0811_stop() {
  m0811_running = false;
}

static void m0811_routes() {
  extern WebServer server;
  server.on("/api/wpa3 downgrade inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa3 downgrade inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa3 downgrade inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa3 downgrade inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa3 downgrade inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0811_running ? 1 : 0) + ",\"count\":" +
                    String(m0811_count) + ",\"errors\":" + String(m0811_errors) + "}");
  });
}
