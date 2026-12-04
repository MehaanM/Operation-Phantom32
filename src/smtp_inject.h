#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// smtp_inject: Inject SMTP DATA frames to manipulate email relay
static bool c3_051_running = false;
static TaskHandle_t c3_051_task = nullptr;
static uint32_t c3_051_count = 0;
static uint32_t c3_051_errors = 0;

static void c3_051_run(void *) {
  c3_051_count = 0;
  c3_051_errors = 0;
  while (c3_051_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_051_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_051_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_051_start(const String &q) {
  if (c3_051_running)
    return false;
  c3_051_running = true;
  xTaskCreate(c3_051_run, "smtp_inject", 4096, nullptr, 5, &c3_051_task);
  return true;
}

static void c3_051_stop() {
  c3_051_running = false;
}

static void c3_051_routes() {
  extern WebServer server;
  server.on("/api/smtp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("smtp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/smtp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("smtp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/smtp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_051_running ? 1 : 0) + ",\"count\":" +
                    String(c3_051_count) + ",\"errors\":" + String(c3_051_errors) + "}");
  });
}
