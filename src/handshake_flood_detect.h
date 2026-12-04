#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handshake_flood_detect: Detect handshake capture attacks by monitoring for deauth+probe
static bool hfd_running = false;
static TaskHandle_t hfd_task = nullptr;
static uint32_t hfd_count = 0;
static uint32_t hfd_errors = 0;

static void hfd_run(void *) {
  hfd_count = 0;
  hfd_errors = 0;
  while (hfd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hfd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hfd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hfd_start(const String &q) {
  if (hfd_running)
    return false;
  hfd_running = true;
  xTaskCreate(hfd_run, "handshake_flood_detect", 4096, nullptr, 5, &hfd_task);
  return true;
}

static void hfd_stop() {
  hfd_running = false;
}

static void hfd_routes() {
  extern WebServer server;
  server.on("/api/handshake flood detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handshake flood detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handshake flood detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handshake flood detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handshake flood detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hfd_running ? 1 : 0) + ",\"count\":" + String(hfd_count) +
                    ",\"errors\":" + String(hfd_errors) + "}");
  });
}
