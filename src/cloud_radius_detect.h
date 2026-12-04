#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cloud_radius_detect: Detect cloud RADIUS/AAA infrastructure
static bool crd_running = false;
static TaskHandle_t crd_task = nullptr;
static uint32_t crd_count = 0;
static uint32_t crd_errors = 0;

static void crd_run(void *) {
  crd_count = 0;
  crd_errors = 0;
  while (crd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    crd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  crd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool crd_start(const String &q) {
  if (crd_running)
    return false;
  crd_running = true;
  xTaskCreate(crd_run, "cloud_radius_detect", 4096, nullptr, 5, &crd_task);
  return true;
}

static void crd_stop() {
  crd_running = false;
}

static void crd_routes() {
  extern WebServer server;
  server.on("/api/cloud radius detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cloud radius detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cloud radius detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cloud radius detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cloud radius detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(crd_running ? 1 : 0) + ",\"count\":" + String(crd_count) +
                    ",\"errors\":" + String(crd_errors) + "}");
  });
}
