#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rlogin_inject: Inject rlogin authentication bypass frames
static bool c3_055_running = false;
static TaskHandle_t c3_055_task = nullptr;
static uint32_t c3_055_count = 0;
static uint32_t c3_055_errors = 0;

static void c3_055_run(void *) {
  c3_055_count = 0;
  c3_055_errors = 0;
  while (c3_055_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_055_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_055_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_055_start(const String &q) {
  if (c3_055_running)
    return false;
  c3_055_running = true;
  xTaskCreate(c3_055_run, "rlogin_inject", 4096, nullptr, 5, &c3_055_task);
  return true;
}

static void c3_055_stop() {
  c3_055_running = false;
}

static void c3_055_routes() {
  extern WebServer server;
  server.on("/api/rlogin inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rlogin inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rlogin inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rlogin inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rlogin inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_055_running ? 1 : 0) + ",\"count\":" +
                    String(c3_055_count) + ",\"errors\":" + String(c3_055_errors) + "}");
  });
}
