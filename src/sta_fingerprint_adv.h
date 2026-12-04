#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_fingerprint_adv: Advanced station fingerprinting from probe IEs and timing
static bool m0681_running = false;
static TaskHandle_t m0681_task = nullptr;
static uint32_t m0681_count = 0;
static uint32_t m0681_errors = 0;

static void m0681_run(void *) {
  m0681_count = 0;
  m0681_errors = 0;
  while (m0681_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0681_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0681_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0681_start(const String &q) {
  if (m0681_running)
    return false;
  m0681_running = true;
  xTaskCreate(m0681_run, "sta_fingerprint_adv", 4096, nullptr, 5, &m0681_task);
  return true;
}

static void m0681_stop() {
  m0681_running = false;
}

static void m0681_routes() {
  extern WebServer server;
  server.on("/api/sta fingerprint adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta fingerprint adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta fingerprint adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta fingerprint adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta fingerprint adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0681_running ? 1 : 0) + ",\"count\":" +
                    String(m0681_count) + ",\"errors\":" + String(m0681_errors) + "}");
  });
}
