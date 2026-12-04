#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa3_sae_timing: Timing oracle attack on WPA3 SAE anti-clogging tokens
static bool wst_running = false;
static TaskHandle_t wst_task = nullptr;
static uint32_t wst_count = 0;
static uint32_t wst_errors = 0;

static void wst_run(void *) {
  wst_count = 0;
  wst_errors = 0;
  while (wst_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wst_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wst_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wst_start(const String &q) {
  if (wst_running)
    return false;
  wst_running = true;
  xTaskCreate(wst_run, "wpa3_sae_timing", 4096, nullptr, 5, &wst_task);
  return true;
}

static void wst_stop() {
  wst_running = false;
}

static void wst_routes() {
  extern WebServer server;
  server.on("/api/wpa3 sae timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa3 sae timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa3 sae timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa3 sae timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa3 sae timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wst_running ? 1 : 0) + ",\"count\":" + String(wst_count) +
                    ",\"errors\":" + String(wst_errors) + "}");
  });
}
