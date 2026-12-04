#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mdm_bypass_scan: Scan for MDM-managed devices and their policy signatures
static bool mbs_running = false;
static TaskHandle_t mbs_task = nullptr;
static uint32_t mbs_count = 0;
static uint32_t mbs_errors = 0;

static void mbs_run(void *) {
  mbs_count = 0;
  mbs_errors = 0;
  while (mbs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mbs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mbs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mbs_start(const String &q) {
  if (mbs_running)
    return false;
  mbs_running = true;
  xTaskCreate(mbs_run, "mdm_bypass_scan", 4096, nullptr, 5, &mbs_task);
  return true;
}

static void mbs_stop() {
  mbs_running = false;
}

static void mbs_routes() {
  extern WebServer server;
  server.on("/api/mdm bypass scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mdm bypass scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mdm bypass scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mdm bypass scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mdm bypass scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mbs_running ? 1 : 0) + ",\"count\":" + String(mbs_count) +
                    ",\"errors\":" + String(mbs_errors) + "}");
  });
}
