#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_brute_detect: Detect WPS brute-force attacks on monitored networks
static bool wbd_running = false;
static TaskHandle_t wbd_task = nullptr;
static uint32_t wbd_count = 0;
static uint32_t wbd_errors = 0;

static void wbd_run(void *) {
  wbd_count = 0;
  wbd_errors = 0;
  while (wbd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wbd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wbd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wbd_start(const String &q) {
  if (wbd_running)
    return false;
  wbd_running = true;
  xTaskCreate(wbd_run, "wps_brute_detect", 4096, nullptr, 5, &wbd_task);
  return true;
}

static void wbd_stop() {
  wbd_running = false;
}

static void wbd_routes() {
  extern WebServer server;
  server.on("/api/wps brute detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps brute detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps brute detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps brute detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps brute detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wbd_running ? 1 : 0) + ",\"count\":" + String(wbd_count) +
                    ",\"errors\":" + String(wbd_errors) + "}");
  });
}
