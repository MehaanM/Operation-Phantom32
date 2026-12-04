#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_replay: Replay a captured probe exchange to re-trigger AP responses
static bool pr_running = false;
static TaskHandle_t pr_task = nullptr;
static uint32_t pr_count = 0;
static uint32_t pr_errors = 0;

static void pr_run(void *) {
  pr_count = 0;
  pr_errors = 0;
  while (pr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pr_start(const String &q) {
  if (pr_running)
    return false;
  pr_running = true;
  xTaskCreate(pr_run, "probe_replay", 4096, nullptr, 5, &pr_task);
  return true;
}

static void pr_stop() {
  pr_running = false;
}

static void pr_routes() {
  extern WebServer server;
  server.on("/api/probe replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pr_running ? 1 : 0) + ",\"count\":" + String(pr_count) +
                    ",\"errors\":" + String(pr_errors) + "}");
  });
}
