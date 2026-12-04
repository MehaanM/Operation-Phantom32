#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// button_trigger: Hardware button trigger to start/stop configured modules
static bool bt1_running = false;
static TaskHandle_t bt1_task = nullptr;
static uint32_t bt1_count = 0;
static uint32_t bt1_errors = 0;

static void bt1_run(void *) {
  bt1_count = 0;
  bt1_errors = 0;
  while (bt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bt1_start(const String &q) {
  if (bt1_running)
    return false;
  bt1_running = true;
  xTaskCreate(bt1_run, "button_trigger", 4096, nullptr, 5, &bt1_task);
  return true;
}

static void bt1_stop() {
  bt1_running = false;
}

static void bt1_routes() {
  extern WebServer server;
  server.on("/api/button trigger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("button trigger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/button trigger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("button trigger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/button trigger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bt1_running ? 1 : 0) + ",\"count\":" + String(bt1_count) +
                    ",\"errors\":" + String(bt1_errors) + "}");
  });
}
