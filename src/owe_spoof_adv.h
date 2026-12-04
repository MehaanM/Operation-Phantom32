#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// owe_spoof_adv: Advanced OWE spoof using crafted ECDH key pair
static bool m0806_running = false;
static TaskHandle_t m0806_task = nullptr;
static uint32_t m0806_count = 0;
static uint32_t m0806_errors = 0;

static void m0806_run(void *) {
  m0806_count = 0;
  m0806_errors = 0;
  while (m0806_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0806_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0806_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0806_start(const String &q) {
  if (m0806_running)
    return false;
  m0806_running = true;
  xTaskCreate(m0806_run, "owe_spoof_adv", 4096, nullptr, 5, &m0806_task);
  return true;
}

static void m0806_stop() {
  m0806_running = false;
}

static void m0806_routes() {
  extern WebServer server;
  server.on("/api/owe spoof adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("owe spoof adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/owe spoof adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("owe spoof adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/owe spoof adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0806_running ? 1 : 0) + ",\"count\":" +
                    String(m0806_count) + ",\"errors\":" + String(m0806_errors) + "}");
  });
}
