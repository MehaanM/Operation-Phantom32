#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dh_weak_detect: Detect weak Diffie-Hellman parameters in key exchanges
static bool dwd_running = false;
static TaskHandle_t dwd_task = nullptr;
static uint32_t dwd_count = 0;
static uint32_t dwd_errors = 0;

static void dwd_run(void *) {
  dwd_count = 0;
  dwd_errors = 0;
  while (dwd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dwd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dwd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dwd_start(const String &q) {
  if (dwd_running)
    return false;
  dwd_running = true;
  xTaskCreate(dwd_run, "dh_weak_detect", 4096, nullptr, 5, &dwd_task);
  return true;
}

static void dwd_stop() {
  dwd_running = false;
}

static void dwd_routes() {
  extern WebServer server;
  server.on("/api/dh weak detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dh weak detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dh weak detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dh weak detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dh weak detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dwd_running ? 1 : 0) + ",\"count\":" + String(dwd_count) +
                    ",\"errors\":" + String(dwd_errors) + "}");
  });
}
