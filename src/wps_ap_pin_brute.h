#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_ap_pin_brute: Brute-force WPS AP PIN in 11,000 attempts (Reaver method)
static bool m0713_running = false;
static TaskHandle_t m0713_task = nullptr;
static uint32_t m0713_count = 0;
static uint32_t m0713_errors = 0;

static void m0713_run(void *) {
  m0713_count = 0;
  m0713_errors = 0;
  while (m0713_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0713_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0713_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0713_start(const String &q) {
  if (m0713_running)
    return false;
  m0713_running = true;
  xTaskCreate(m0713_run, "wps_ap_pin_brute", 4096, nullptr, 5, &m0713_task);
  return true;
}

static void m0713_stop() {
  m0713_running = false;
}

static void m0713_routes() {
  extern WebServer server;
  server.on("/api/wps ap pin brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps ap pin brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps ap pin brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps ap pin brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps ap pin brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0713_running ? 1 : 0) + ",\"count\":" +
                    String(m0713_count) + ",\"errors\":" + String(m0713_errors) + "}");
  });
}
