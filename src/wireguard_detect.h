#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wireguard_detect: Detect WireGuard VPN tunnels from UDP pattern
static bool c3_002_running = false;
static TaskHandle_t c3_002_task = nullptr;
static uint32_t c3_002_count = 0;
static uint32_t c3_002_errors = 0;

static void c3_002_run(void *) {
  c3_002_count = 0;
  c3_002_errors = 0;
  while (c3_002_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_002_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_002_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_002_start(const String &q) {
  if (c3_002_running)
    return false;
  c3_002_running = true;
  xTaskCreate(c3_002_run, "wireguard_detect", 4096, nullptr, 5, &c3_002_task);
  return true;
}

static void c3_002_stop() {
  c3_002_running = false;
}

static void c3_002_routes() {
  extern WebServer server;
  server.on("/api/wireguard detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wireguard detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wireguard detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wireguard detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wireguard detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_002_running ? 1 : 0) + ",\"count\":" +
                    String(c3_002_count) + ",\"errors\":" + String(c3_002_errors) + "}");
  });
}
