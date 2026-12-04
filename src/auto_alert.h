#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// auto_alert: Automatic alerting via serial/LED when threats are detected
static bool aa_running = false;
static TaskHandle_t aa_task = nullptr;
static uint32_t aa_count = 0;
static uint32_t aa_errors = 0;

static void aa_run(void *) {
  aa_count = 0;
  aa_errors = 0;
  while (aa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    aa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  aa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool aa_start(const String &q) {
  if (aa_running)
    return false;
  aa_running = true;
  xTaskCreate(aa_run, "auto_alert", 4096, nullptr, 5, &aa_task);
  return true;
}

static void aa_stop() {
  aa_running = false;
}

static void aa_routes() {
  extern WebServer server;
  server.on("/api/auto alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("auto alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/auto alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("auto alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/auto alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(aa_running ? 1 : 0) + ",\"count\":" + String(aa_count) +
                    ",\"errors\":" + String(aa_errors) + "}");
  });
}
