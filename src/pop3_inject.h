#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pop3_inject: Inject POP3 responses to deliver crafted messages
static bool c3_052_running = false;
static TaskHandle_t c3_052_task = nullptr;
static uint32_t c3_052_count = 0;
static uint32_t c3_052_errors = 0;

static void c3_052_run(void *) {
  c3_052_count = 0;
  c3_052_errors = 0;
  while (c3_052_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_052_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_052_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_052_start(const String &q) {
  if (c3_052_running)
    return false;
  c3_052_running = true;
  xTaskCreate(c3_052_run, "pop3_inject", 4096, nullptr, 5, &c3_052_task);
  return true;
}

static void c3_052_stop() {
  c3_052_running = false;
}

static void c3_052_routes() {
  extern WebServer server;
  server.on("/api/pop3 inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pop3 inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pop3 inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pop3 inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pop3 inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_052_running ? 1 : 0) + ",\"count\":" +
                    String(c3_052_count) + ",\"errors\":" + String(c3_052_errors) + "}");
  });
}
