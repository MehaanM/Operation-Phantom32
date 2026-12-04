#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// google_fast_pair_scan: Scan for Google Fast Pair advertisements
static bool gfps_running = false;
static TaskHandle_t gfps_task = nullptr;
static uint32_t gfps_count = 0;
static uint32_t gfps_errors = 0;

static void gfps_run(void *) {
  gfps_count = 0;
  gfps_errors = 0;
  while (gfps_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gfps_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gfps_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gfps_start(const String &q) {
  if (gfps_running)
    return false;
  gfps_running = true;
  xTaskCreate(gfps_run, "google_fast_pair_scan", 4096, nullptr, 5, &gfps_task);
  return true;
}

static void gfps_stop() {
  gfps_running = false;
}

static void gfps_routes() {
  extern WebServer server;
  server.on("/api/google fast pair scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("google fast pair scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/google fast pair scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("google fast pair scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/google fast pair scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gfps_running ? 1 : 0) + ",\"count\":" +
                    String(gfps_count) + ",\"errors\":" + String(gfps_errors) + "}");
  });
}
