#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// forensic_compare: Compare two forensic snapshots to identify changes
static bool fc_running = false;
static TaskHandle_t fc_task = nullptr;
static uint32_t fc_count = 0;
static uint32_t fc_errors = 0;

static void fc_run(void *) {
  fc_count = 0;
  fc_errors = 0;
  while (fc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fc_start(const String &q) {
  if (fc_running)
    return false;
  fc_running = true;
  xTaskCreate(fc_run, "forensic_compare", 4096, nullptr, 5, &fc_task);
  return true;
}

static void fc_stop() {
  fc_running = false;
}

static void fc_routes() {
  extern WebServer server;
  server.on("/api/forensic compare/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("forensic compare", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/forensic compare/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("forensic compare");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/forensic compare/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fc_running ? 1 : 0) + ",\"count\":" + String(fc_count) +
                    ",\"errors\":" + String(fc_errors) + "}");
  });
}
