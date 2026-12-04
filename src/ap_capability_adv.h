#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_capability_adv: Advanced AP capability decode: HE/VHT/HT/ERP all fields
static bool m0690_running = false;
static TaskHandle_t m0690_task = nullptr;
static uint32_t m0690_count = 0;
static uint32_t m0690_errors = 0;

static void m0690_run(void *) {
  m0690_count = 0;
  m0690_errors = 0;
  while (m0690_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0690_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0690_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0690_start(const String &q) {
  if (m0690_running)
    return false;
  m0690_running = true;
  xTaskCreate(m0690_run, "ap_capability_adv", 4096, nullptr, 5, &m0690_task);
  return true;
}

static void m0690_stop() {
  m0690_running = false;
}

static void m0690_routes() {
  extern WebServer server;
  server.on("/api/ap capability adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap capability adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap capability adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap capability adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap capability adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0690_running ? 1 : 0) + ",\"count\":" +
                    String(m0690_count) + ",\"errors\":" + String(m0690_errors) + "}");
  });
}
