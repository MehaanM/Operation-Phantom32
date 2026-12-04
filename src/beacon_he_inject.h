#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_he_inject: Inject beacons with crafted HE Capabilities IE
static bool m0612_running = false;
static TaskHandle_t m0612_task = nullptr;
static uint32_t m0612_count = 0;
static uint32_t m0612_errors = 0;

static void m0612_run(void *) {
  m0612_count = 0;
  m0612_errors = 0;
  while (m0612_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0612_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0612_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0612_start(const String &q) {
  if (m0612_running)
    return false;
  m0612_running = true;
  xTaskCreate(m0612_run, "beacon_he_inject", 4096, nullptr, 5, &m0612_task);
  return true;
}

static void m0612_stop() {
  m0612_running = false;
}

static void m0612_routes() {
  extern WebServer server;
  server.on("/api/beacon he inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon he inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon he inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon he inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon he inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0612_running ? 1 : 0) + ",\"count\":" +
                    String(m0612_count) + ",\"errors\":" + String(m0612_errors) + "}");
  });
}
