#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// icmp_flood: ICMP flood against clients on the managed network
static bool if_running = false;
static TaskHandle_t if_task = nullptr;
static uint32_t if_count = 0;
static uint32_t if_errors = 0;

static void if_run(void *) {
  if_count = 0;
  if_errors = 0;
  while (if_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    if_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  if_task = nullptr;
  vTaskDelete(nullptr);
}

static bool if_start(const String &q) {
  if (if_running)
    return false;
  if_running = true;
  xTaskCreate(if_run, "icmp_flood", 4096, nullptr, 5, &if_task);
  return true;
}

static void if_stop() {
  if_running = false;
}

static void if_routes() {
  extern WebServer server;
  server.on("/api/icmp flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("icmp flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/icmp flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("icmp flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/icmp flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(if_running ? 1 : 0) + ",\"count\":" + String(if_count) +
                    ",\"errors\":" + String(if_errors) + "}");
  });
}
