#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cipher_suite_scan: Enumerate supported TLS cipher suites on target services
static bool css_running = false;
static TaskHandle_t css_task = nullptr;
static uint32_t css_count = 0;
static uint32_t css_errors = 0;

static void css_run(void *) {
  css_count = 0;
  css_errors = 0;
  while (css_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    css_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  css_task = nullptr;
  vTaskDelete(nullptr);
}

static bool css_start(const String &q) {
  if (css_running)
    return false;
  css_running = true;
  xTaskCreate(css_run, "cipher_suite_scan", 4096, nullptr, 5, &css_task);
  return true;
}

static void css_stop() {
  css_running = false;
}

static void css_routes() {
  extern WebServer server;
  server.on("/api/cipher suite scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cipher suite scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cipher suite scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cipher suite scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cipher suite scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(css_running ? 1 : 0) + ",\"count\":" + String(css_count) +
                    ",\"errors\":" + String(css_errors) + "}");
  });
}
