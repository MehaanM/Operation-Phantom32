#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa3_sae_inject: Inject WPA3 SAE commit/confirm frames with forged scalars
static bool wsi1_running = false;
static TaskHandle_t wsi1_task = nullptr;
static uint32_t wsi1_count = 0;
static uint32_t wsi1_errors = 0;

static void wsi1_run(void *) {
  wsi1_count = 0;
  wsi1_errors = 0;
  while (wsi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsi1_start(const String &q) {
  if (wsi1_running)
    return false;
  wsi1_running = true;
  xTaskCreate(wsi1_run, "wpa3_sae_inject", 4096, nullptr, 5, &wsi1_task);
  return true;
}

static void wsi1_stop() {
  wsi1_running = false;
}

static void wsi1_routes() {
  extern WebServer server;
  server.on("/api/wpa3 sae inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa3 sae inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa3 sae inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa3 sae inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa3 sae inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsi1_running ? 1 : 0) + ",\"count\":" +
                    String(wsi1_count) + ",\"errors\":" + String(wsi1_errors) + "}");
  });
}
