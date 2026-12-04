#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssid_permutation: Generate and inject SSID permutations from observed names
static bool m0635_running = false;
static TaskHandle_t m0635_task = nullptr;
static uint32_t m0635_count = 0;
static uint32_t m0635_errors = 0;

static void m0635_run(void *) {
  m0635_count = 0;
  m0635_errors = 0;
  while (m0635_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0635_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0635_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0635_start(const String &q) {
  if (m0635_running)
    return false;
  m0635_running = true;
  xTaskCreate(m0635_run, "ssid_permutation", 4096, nullptr, 5, &m0635_task);
  return true;
}

static void m0635_stop() {
  m0635_running = false;
}

static void m0635_routes() {
  extern WebServer server;
  server.on("/api/ssid permutation/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssid permutation", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssid permutation/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssid permutation");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssid permutation/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0635_running ? 1 : 0) + ",\"count\":" +
                    String(m0635_count) + ",\"errors\":" + String(m0635_errors) + "}");
  });
}
