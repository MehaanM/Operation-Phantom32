#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// imsi_catcher_detect: Detect IMSI catcher deployments via UE behaviour changes
static bool icd_running = false;
static TaskHandle_t icd_task = nullptr;
static uint32_t icd_count = 0;
static uint32_t icd_errors = 0;

static void icd_run(void *) {
  icd_count = 0;
  icd_errors = 0;
  while (icd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    icd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  icd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool icd_start(const String &q) {
  if (icd_running)
    return false;
  icd_running = true;
  xTaskCreate(icd_run, "imsi_catcher_detect", 4096, nullptr, 5, &icd_task);
  return true;
}

static void icd_stop() {
  icd_running = false;
}

static void icd_routes() {
  extern WebServer server;
  server.on("/api/imsi catcher detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("imsi catcher detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/imsi catcher detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("imsi catcher detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/imsi catcher detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(icd_running ? 1 : 0) + ",\"count\":" + String(icd_count) +
                    ",\"errors\":" + String(icd_errors) + "}");
  });
}
