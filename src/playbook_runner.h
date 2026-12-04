#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// playbook_runner: Execute named attack playbooks from SD card
static bool pr3_running = false;
static TaskHandle_t pr3_task = nullptr;
static uint32_t pr3_count = 0;
static uint32_t pr3_errors = 0;

static void pr3_run(void *) {
  pr3_count = 0;
  pr3_errors = 0;
  while (pr3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pr3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pr3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pr3_start(const String &q) {
  if (pr3_running)
    return false;
  pr3_running = true;
  xTaskCreate(pr3_run, "playbook_runner", 4096, nullptr, 5, &pr3_task);
  return true;
}

static void pr3_stop() {
  pr3_running = false;
}

static void pr3_routes() {
  extern WebServer server;
  server.on("/api/playbook runner/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("playbook runner", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/playbook runner/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("playbook runner");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/playbook runner/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pr3_running ? 1 : 0) + ",\"count\":" + String(pr3_count) +
                    ",\"errors\":" + String(pr3_errors) + "}");
  });
}
