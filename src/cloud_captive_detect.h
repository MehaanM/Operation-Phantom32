#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cloud_captive_detect: Detect cloud-hosted captive portal implementations
static bool ccd_running = false;
static TaskHandle_t ccd_task = nullptr;
static uint32_t ccd_count = 0;
static uint32_t ccd_errors = 0;

static void ccd_run(void *) {
  ccd_count = 0;
  ccd_errors = 0;
  while (ccd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ccd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ccd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ccd_start(const String &q) {
  if (ccd_running)
    return false;
  ccd_running = true;
  xTaskCreate(ccd_run, "cloud_captive_detect", 4096, nullptr, 5, &ccd_task);
  return true;
}

static void ccd_stop() {
  ccd_running = false;
}

static void ccd_routes() {
  extern WebServer server;
  server.on("/api/cloud captive detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cloud captive detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cloud captive detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cloud captive detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cloud captive detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ccd_running ? 1 : 0) + ",\"count\":" + String(ccd_count) +
                    ",\"errors\":" + String(ccd_errors) + "}");
  });
}
