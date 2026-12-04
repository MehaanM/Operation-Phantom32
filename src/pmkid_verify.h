#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmkid_verify: Verify a captured PMKID against known passphrase
static bool m0716_running = false;
static TaskHandle_t m0716_task = nullptr;
static uint32_t m0716_count = 0;
static uint32_t m0716_errors = 0;

static void m0716_run(void *) {
  m0716_count = 0;
  m0716_errors = 0;
  while (m0716_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0716_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0716_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0716_start(const String &q) {
  if (m0716_running)
    return false;
  m0716_running = true;
  xTaskCreate(m0716_run, "pmkid_verify", 4096, nullptr, 5, &m0716_task);
  return true;
}

static void m0716_stop() {
  m0716_running = false;
}

static void m0716_routes() {
  extern WebServer server;
  server.on("/api/pmkid verify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmkid verify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmkid verify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmkid verify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmkid verify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0716_running ? 1 : 0) + ",\"count\":" +
                    String(m0716_count) + ",\"errors\":" + String(m0716_errors) + "}");
  });
}
