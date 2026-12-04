#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// alert_escalate: Escalate alerts based on severity thresholds and rules
static bool ae_running = false;
static TaskHandle_t ae_task = nullptr;
static uint32_t ae_count = 0;
static uint32_t ae_errors = 0;

static void ae_run(void *) {
  ae_count = 0;
  ae_errors = 0;
  while (ae_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ae_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ae_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ae_start(const String &q) {
  if (ae_running)
    return false;
  ae_running = true;
  xTaskCreate(ae_run, "alert_escalate", 4096, nullptr, 5, &ae_task);
  return true;
}

static void ae_stop() {
  ae_running = false;
}

static void ae_routes() {
  extern WebServer server;
  server.on("/api/alert escalate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("alert escalate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/alert escalate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("alert escalate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/alert escalate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ae_running ? 1 : 0) + ",\"count\":" + String(ae_count) +
                    ",\"errors\":" + String(ae_errors) + "}");
  });
}
