#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// telnet_inject: Inject Telnet option frames to hijack sessions
static bool c3_054_running = false;
static TaskHandle_t c3_054_task = nullptr;
static uint32_t c3_054_count = 0;
static uint32_t c3_054_errors = 0;

static void c3_054_run(void *) {
  c3_054_count = 0;
  c3_054_errors = 0;
  while (c3_054_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_054_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_054_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_054_start(const String &q) {
  if (c3_054_running)
    return false;
  c3_054_running = true;
  xTaskCreate(c3_054_run, "telnet_inject", 4096, nullptr, 5, &c3_054_task);
  return true;
}

static void c3_054_stop() {
  c3_054_running = false;
}

static void c3_054_routes() {
  extern WebServer server;
  server.on("/api/telnet inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("telnet inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/telnet inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("telnet inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/telnet inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_054_running ? 1 : 0) + ",\"count\":" +
                    String(c3_054_count) + ",\"errors\":" + String(c3_054_errors) + "}");
  });
}
