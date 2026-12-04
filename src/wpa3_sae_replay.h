#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa3_sae_replay: Replay captured WPA3 SAE exchanges
static bool wsr_running = false;
static TaskHandle_t wsr_task = nullptr;
static uint32_t wsr_count = 0;
static uint32_t wsr_errors = 0;

static void wsr_run(void *) {
  wsr_count = 0;
  wsr_errors = 0;
  while (wsr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsr_start(const String &q) {
  if (wsr_running)
    return false;
  wsr_running = true;
  xTaskCreate(wsr_run, "wpa3_sae_replay", 4096, nullptr, 5, &wsr_task);
  return true;
}

static void wsr_stop() {
  wsr_running = false;
}

static void wsr_routes() {
  extern WebServer server;
  server.on("/api/wpa3 sae replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa3 sae replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa3 sae replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa3 sae replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa3 sae replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsr_running ? 1 : 0) + ",\"count\":" + String(wsr_count) +
                    ",\"errors\":" + String(wsr_errors) + "}");
  });
}
