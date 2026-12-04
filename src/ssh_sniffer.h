#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssh_sniffer: Detect and log SSH connection attempts
static bool ss_running = false;
static TaskHandle_t ss_task = nullptr;
static uint32_t ss_count = 0;
static uint32_t ss_errors = 0;

static void ss_run(void *) {
  ss_count = 0;
  ss_errors = 0;
  while (ss_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ss_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ss_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ss_start(const String &q) {
  if (ss_running)
    return false;
  ss_running = true;
  xTaskCreate(ss_run, "ssh_sniffer", 4096, nullptr, 5, &ss_task);
  return true;
}

static void ss_stop() {
  ss_running = false;
}

static void ss_routes() {
  extern WebServer server;
  server.on("/api/ssh sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssh sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssh sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssh sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssh sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ss_running ? 1 : 0) + ",\"count\":" + String(ss_count) +
                    ",\"errors\":" + String(ss_errors) + "}");
  });
}
