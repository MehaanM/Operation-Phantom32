#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// https_strip: HTTPS to HTTP downgrade for plain-text credential capture
static bool hs1_running = false;
static TaskHandle_t hs1_task = nullptr;
static uint32_t hs1_count = 0;
static uint32_t hs1_errors = 0;

static void hs1_run(void *) {
  hs1_count = 0;
  hs1_errors = 0;
  while (hs1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hs1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hs1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hs1_start(const String &q) {
  if (hs1_running)
    return false;
  hs1_running = true;
  xTaskCreate(hs1_run, "https_strip", 4096, nullptr, 5, &hs1_task);
  return true;
}

static void hs1_stop() {
  hs1_running = false;
}

static void hs1_routes() {
  extern WebServer server;
  server.on("/api/https strip/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("https strip", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/https strip/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("https strip");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/https strip/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hs1_running ? 1 : 0) + ",\"count\":" + String(hs1_count) +
                    ",\"errors\":" + String(hs1_errors) + "}");
  });
}
