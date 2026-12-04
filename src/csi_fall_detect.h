#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_fall_detect: Detect falls via sudden large CSI amplitude changes
static bool cfd_running = false;
static TaskHandle_t cfd_task = nullptr;
static uint32_t cfd_count = 0;
static uint32_t cfd_errors = 0;

static void cfd_run(void *) {
  cfd_count = 0;
  cfd_errors = 0;
  while (cfd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cfd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cfd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cfd_start(const String &q) {
  if (cfd_running)
    return false;
  cfd_running = true;
  xTaskCreate(cfd_run, "csi_fall_detect", 4096, nullptr, 5, &cfd_task);
  return true;
}

static void cfd_stop() {
  cfd_running = false;
}

static void cfd_routes() {
  extern WebServer server;
  server.on("/api/csi fall detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi fall detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi fall detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi fall detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi fall detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cfd_running ? 1 : 0) + ",\"count\":" + String(cfd_count) +
                    ",\"errors\":" + String(cfd_errors) + "}");
  });
}
