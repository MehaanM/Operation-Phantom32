#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mcs_distribution: Track MCS index distribution for all observed links
static bool md1_running = false;
static TaskHandle_t md1_task = nullptr;
static uint32_t md1_count = 0;
static uint32_t md1_errors = 0;

static void md1_run(void *) {
  md1_count = 0;
  md1_errors = 0;
  while (md1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    md1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  md1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool md1_start(const String &q) {
  if (md1_running)
    return false;
  md1_running = true;
  xTaskCreate(md1_run, "mcs_distribution", 4096, nullptr, 5, &md1_task);
  return true;
}

static void md1_stop() {
  md1_running = false;
}

static void md1_routes() {
  extern WebServer server;
  server.on("/api/mcs distribution/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mcs distribution", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mcs distribution/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mcs distribution");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mcs distribution/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(md1_running ? 1 : 0) + ",\"count\":" + String(md1_count) +
                    ",\"errors\":" + String(md1_errors) + "}");
  });
}
