#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ntlm_relay: Relay NTLM authentication to a configured target server
static bool c3_057_running = false;
static TaskHandle_t c3_057_task = nullptr;
static uint32_t c3_057_count = 0;
static uint32_t c3_057_errors = 0;

static void c3_057_run(void *) {
  c3_057_count = 0;
  c3_057_errors = 0;
  while (c3_057_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_057_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_057_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_057_start(const String &q) {
  if (c3_057_running)
    return false;
  c3_057_running = true;
  xTaskCreate(c3_057_run, "ntlm_relay", 4096, nullptr, 5, &c3_057_task);
  return true;
}

static void c3_057_stop() {
  c3_057_running = false;
}

static void c3_057_routes() {
  extern WebServer server;
  server.on("/api/ntlm relay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ntlm relay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ntlm relay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ntlm relay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ntlm relay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_057_running ? 1 : 0) + ",\"count\":" +
                    String(c3_057_count) + ",\"errors\":" + String(c3_057_errors) + "}");
  });
}
