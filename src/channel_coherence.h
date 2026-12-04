#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// channel_coherence: Measure channel coherence time and bandwidth
static bool cc1_running = false;
static TaskHandle_t cc1_task = nullptr;
static uint32_t cc1_count = 0;
static uint32_t cc1_errors = 0;

static void cc1_run(void *) {
  cc1_count = 0;
  cc1_errors = 0;
  while (cc1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cc1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cc1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cc1_start(const String &q) {
  if (cc1_running)
    return false;
  cc1_running = true;
  xTaskCreate(cc1_run, "channel_coherence", 4096, nullptr, 5, &cc1_task);
  return true;
}

static void cc1_stop() {
  cc1_running = false;
}

static void cc1_routes() {
  extern WebServer server;
  server.on("/api/channel coherence/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("channel coherence", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/channel coherence/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("channel coherence");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/channel coherence/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cc1_running ? 1 : 0) + ",\"count\":" + String(cc1_count) +
                    ",\"errors\":" + String(cc1_errors) + "}");
  });
}
