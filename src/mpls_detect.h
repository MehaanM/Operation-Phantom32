#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mpls_detect: Detect MPLS label-switched path traffic
static bool c3_010_running = false;
static TaskHandle_t c3_010_task = nullptr;
static uint32_t c3_010_count = 0;
static uint32_t c3_010_errors = 0;

static void c3_010_run(void *) {
  c3_010_count = 0;
  c3_010_errors = 0;
  while (c3_010_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_010_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_010_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_010_start(const String &q) {
  if (c3_010_running)
    return false;
  c3_010_running = true;
  xTaskCreate(c3_010_run, "mpls_detect", 4096, nullptr, 5, &c3_010_task);
  return true;
}

static void c3_010_stop() {
  c3_010_running = false;
}

static void c3_010_routes() {
  extern WebServer server;
  server.on("/api/mpls detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mpls detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mpls detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mpls detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mpls detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_010_running ? 1 : 0) + ",\"count\":" +
                    String(c3_010_count) + ",\"errors\":" + String(c3_010_errors) + "}");
  });
}
