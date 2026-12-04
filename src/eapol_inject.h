#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eapol_inject: Inject EAPOL key frames with crafted MIC values
static bool c3_019_running = false;
static TaskHandle_t c3_019_task = nullptr;
static uint32_t c3_019_count = 0;
static uint32_t c3_019_errors = 0;

static void c3_019_run(void *) {
  c3_019_count = 0;
  c3_019_errors = 0;
  while (c3_019_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_019_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_019_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_019_start(const String &q) {
  if (c3_019_running)
    return false;
  c3_019_running = true;
  xTaskCreate(c3_019_run, "eapol_inject", 4096, nullptr, 5, &c3_019_task);
  return true;
}

static void c3_019_stop() {
  c3_019_running = false;
}

static void c3_019_routes() {
  extern WebServer server;
  server.on("/api/eapol inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eapol inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eapol inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eapol inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eapol inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_019_running ? 1 : 0) + ",\"count\":" +
                    String(c3_019_count) + ",\"errors\":" + String(c3_019_errors) + "}");
  });
}
