#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tls_version_scan: Scan for deprecated TLS/SSL versions on network services
static bool tvs_running = false;
static TaskHandle_t tvs_task = nullptr;
static uint32_t tvs_count = 0;
static uint32_t tvs_errors = 0;

static void tvs_run(void *) {
  tvs_count = 0;
  tvs_errors = 0;
  while (tvs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tvs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tvs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tvs_start(const String &q) {
  if (tvs_running)
    return false;
  tvs_running = true;
  xTaskCreate(tvs_run, "tls_version_scan", 4096, nullptr, 5, &tvs_task);
  return true;
}

static void tvs_stop() {
  tvs_running = false;
}

static void tvs_routes() {
  extern WebServer server;
  server.on("/api/tls version scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tls version scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tls version scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tls version scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tls version scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tvs_running ? 1 : 0) + ",\"count\":" + String(tvs_count) +
                    ",\"errors\":" + String(tvs_errors) + "}");
  });
}
