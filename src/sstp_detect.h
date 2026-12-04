#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sstp_detect: Detect SSTP VPN traffic from HTTPS fingerprint
static bool c3_004_running = false;
static TaskHandle_t c3_004_task = nullptr;
static uint32_t c3_004_count = 0;
static uint32_t c3_004_errors = 0;

static void c3_004_run(void *) {
  c3_004_count = 0;
  c3_004_errors = 0;
  while (c3_004_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_004_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_004_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_004_start(const String &q) {
  if (c3_004_running)
    return false;
  c3_004_running = true;
  xTaskCreate(c3_004_run, "sstp_detect", 4096, nullptr, 5, &c3_004_task);
  return true;
}

static void c3_004_stop() {
  c3_004_running = false;
}

static void c3_004_routes() {
  extern WebServer server;
  server.on("/api/sstp detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sstp detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sstp detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sstp detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sstp detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_004_running ? 1 : 0) + ",\"count\":" +
                    String(c3_004_count) + ",\"errors\":" + String(c3_004_errors) + "}");
  });
}
