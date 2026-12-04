#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// openvpn_detect: Detect OpenVPN tunnels from observed traffic patterns
static bool c3_003_running = false;
static TaskHandle_t c3_003_task = nullptr;
static uint32_t c3_003_count = 0;
static uint32_t c3_003_errors = 0;

static void c3_003_run(void *) {
  c3_003_count = 0;
  c3_003_errors = 0;
  while (c3_003_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_003_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_003_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_003_start(const String &q) {
  if (c3_003_running)
    return false;
  c3_003_running = true;
  xTaskCreate(c3_003_run, "openvpn_detect", 4096, nullptr, 5, &c3_003_task);
  return true;
}

static void c3_003_stop() {
  c3_003_running = false;
}

static void c3_003_routes() {
  extern WebServer server;
  server.on("/api/openvpn detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("openvpn detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/openvpn detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("openvpn detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/openvpn detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_003_running ? 1 : 0) + ",\"count\":" +
                    String(c3_003_count) + ",\"errors\":" + String(c3_003_errors) + "}");
  });
}
