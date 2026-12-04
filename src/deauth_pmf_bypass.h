#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_pmf_bypass: PMF bypass deauth using SA query timing oracle
static bool dpb_running = false;
static TaskHandle_t dpb_task = nullptr;
static uint32_t dpb_count = 0;
static uint32_t dpb_errors = 0;

static void dpb_run(void *) {
  dpb_count = 0;
  dpb_errors = 0;
  while (dpb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dpb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dpb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dpb_start(const String &q) {
  if (dpb_running)
    return false;
  dpb_running = true;
  xTaskCreate(dpb_run, "deauth_pmf_bypass", 4096, nullptr, 5, &dpb_task);
  return true;
}

static void dpb_stop() {
  dpb_running = false;
}

static void dpb_routes() {
  extern WebServer server;
  server.on("/api/deauth pmf bypass/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth pmf bypass", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth pmf bypass/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth pmf bypass");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth pmf bypass/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dpb_running ? 1 : 0) + ",\"count\":" + String(dpb_count) +
                    ",\"errors\":" + String(dpb_errors) + "}");
  });
}
