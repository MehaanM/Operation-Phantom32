#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cloud_ap_detect: Detect cloud-managed APs (Meraki, Aruba Central, etc.)
static bool cad_running = false;
static TaskHandle_t cad_task = nullptr;
static uint32_t cad_count = 0;
static uint32_t cad_errors = 0;

static void cad_run(void *) {
  cad_count = 0;
  cad_errors = 0;
  while (cad_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cad_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cad_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cad_start(const String &q) {
  if (cad_running)
    return false;
  cad_running = true;
  xTaskCreate(cad_run, "cloud_ap_detect", 4096, nullptr, 5, &cad_task);
  return true;
}

static void cad_stop() {
  cad_running = false;
}

static void cad_routes() {
  extern WebServer server;
  server.on("/api/cloud ap detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cloud ap detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cloud ap detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cloud ap detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cloud ap detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cad_running ? 1 : 0) + ",\"count\":" + String(cad_count) +
                    ",\"errors\":" + String(cad_errors) + "}");
  });
}
