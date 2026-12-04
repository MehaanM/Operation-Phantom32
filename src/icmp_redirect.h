#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// icmp_redirect: Inject ICMP redirect messages to reroute client traffic
static bool ir_running = false;
static TaskHandle_t ir_task = nullptr;
static uint32_t ir_count = 0;
static uint32_t ir_errors = 0;

static void ir_run(void *) {
  ir_count = 0;
  ir_errors = 0;
  while (ir_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ir_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ir_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ir_start(const String &q) {
  if (ir_running)
    return false;
  ir_running = true;
  xTaskCreate(ir_run, "icmp_redirect", 4096, nullptr, 5, &ir_task);
  return true;
}

static void ir_stop() {
  ir_running = false;
}

static void ir_routes() {
  extern WebServer server;
  server.on("/api/icmp redirect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("icmp redirect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/icmp redirect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("icmp redirect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/icmp redirect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ir_running ? 1 : 0) + ",\"count\":" + String(ir_count) +
                    ",\"errors\":" + String(ir_errors) + "}");
  });
}
