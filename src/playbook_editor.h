#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// playbook_editor: Create and edit attack playbooks via serial interface
static bool pe_running = false;
static TaskHandle_t pe_task = nullptr;
static uint32_t pe_count = 0;
static uint32_t pe_errors = 0;

static void pe_run(void *) {
  pe_count = 0;
  pe_errors = 0;
  while (pe_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pe_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pe_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pe_start(const String &q) {
  if (pe_running)
    return false;
  pe_running = true;
  xTaskCreate(pe_run, "playbook_editor", 4096, nullptr, 5, &pe_task);
  return true;
}

static void pe_stop() {
  pe_running = false;
}

static void pe_routes() {
  extern WebServer server;
  server.on("/api/playbook editor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("playbook editor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/playbook editor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("playbook editor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/playbook editor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pe_running ? 1 : 0) + ",\"count\":" + String(pe_count) +
                    ",\"errors\":" + String(pe_errors) + "}");
  });
}
