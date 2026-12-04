#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// nearby_share_scan: Scan for Android Nearby Share advertisement frames
static bool nss_running = false;
static TaskHandle_t nss_task = nullptr;
static uint32_t nss_count = 0;
static uint32_t nss_errors = 0;

static void nss_run(void *) {
  nss_count = 0;
  nss_errors = 0;
  while (nss_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nss_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nss_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nss_start(const String &q) {
  if (nss_running)
    return false;
  nss_running = true;
  xTaskCreate(nss_run, "nearby_share_scan", 4096, nullptr, 5, &nss_task);
  return true;
}

static void nss_stop() {
  nss_running = false;
}

static void nss_routes() {
  extern WebServer server;
  server.on("/api/nearby share scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("nearby share scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/nearby share scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("nearby share scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nearby share scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nss_running ? 1 : 0) + ",\"count\":" + String(nss_count) +
                    ",\"errors\":" + String(nss_errors) + "}");
  });
}
