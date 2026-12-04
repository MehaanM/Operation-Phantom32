#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// hsts_bypass_detect: Detect HSTS bypass attempts in network traffic
static bool hbd_running = false;
static TaskHandle_t hbd_task = nullptr;
static uint32_t hbd_count = 0;
static uint32_t hbd_errors = 0;

static void hbd_run(void *) {
  hbd_count = 0;
  hbd_errors = 0;
  while (hbd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hbd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hbd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hbd_start(const String &q) {
  if (hbd_running)
    return false;
  hbd_running = true;
  xTaskCreate(hbd_run, "hsts_bypass_detect", 4096, nullptr, 5, &hbd_task);
  return true;
}

static void hbd_stop() {
  hbd_running = false;
}

static void hbd_routes() {
  extern WebServer server;
  server.on("/api/hsts bypass detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("hsts bypass detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/hsts bypass detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("hsts bypass detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/hsts bypass detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hbd_running ? 1 : 0) + ",\"count\":" + String(hbd_count) +
                    ",\"errors\":" + String(hbd_errors) + "}");
  });
}
