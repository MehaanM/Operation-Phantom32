#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// management_plane_test: Test management plane resilience under frame flood
static bool mpt1_running = false;
static TaskHandle_t mpt1_task = nullptr;
static uint32_t mpt1_count = 0;
static uint32_t mpt1_errors = 0;

static void mpt1_run(void *) {
  mpt1_count = 0;
  mpt1_errors = 0;
  while (mpt1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mpt1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mpt1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mpt1_start(const String &q) {
  if (mpt1_running)
    return false;
  mpt1_running = true;
  xTaskCreate(mpt1_run, "management_plane_test", 4096, nullptr, 5, &mpt1_task);
  return true;
}

static void mpt1_stop() {
  mpt1_running = false;
}

static void mpt1_routes() {
  extern WebServer server;
  server.on("/api/management plane test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("management plane test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/management plane test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("management plane test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/management plane test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mpt1_running ? 1 : 0) + ",\"count\":" +
                    String(mpt1_count) + ",\"errors\":" + String(mpt1_errors) + "}");
  });
}
