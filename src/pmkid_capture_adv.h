#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmkid_capture_adv: Advanced PMKID capture with BSSID targeting and retry
static bool m0715_running = false;
static TaskHandle_t m0715_task = nullptr;
static uint32_t m0715_count = 0;
static uint32_t m0715_errors = 0;

static void m0715_run(void *) {
  m0715_count = 0;
  m0715_errors = 0;
  while (m0715_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0715_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0715_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0715_start(const String &q) {
  if (m0715_running)
    return false;
  m0715_running = true;
  xTaskCreate(m0715_run, "pmkid_capture_adv", 4096, nullptr, 5, &m0715_task);
  return true;
}

static void m0715_stop() {
  m0715_running = false;
}

static void m0715_routes() {
  extern WebServer server;
  server.on("/api/pmkid capture adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmkid capture adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmkid capture adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmkid capture adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmkid capture adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0715_running ? 1 : 0) + ",\"count\":" +
                    String(m0715_count) + ",\"errors\":" + String(m0715_errors) + "}");
  });
}
