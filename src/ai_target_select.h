#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ai_target_select: AI-driven target selection based on vulnerability scores
static bool ats_running = false;
static TaskHandle_t ats_task = nullptr;
static uint32_t ats_count = 0;
static uint32_t ats_errors = 0;

static void ats_run(void *) {
  ats_count = 0;
  ats_errors = 0;
  while (ats_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ats_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ats_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ats_start(const String &q) {
  if (ats_running)
    return false;
  ats_running = true;
  xTaskCreate(ats_run, "ai_target_select", 4096, nullptr, 5, &ats_task);
  return true;
}

static void ats_stop() {
  ats_running = false;
}

static void ats_routes() {
  extern WebServer server;
  server.on("/api/ai target select/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ai target select", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ai target select/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ai target select");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ai target select/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ats_running ? 1 : 0) + ",\"count\":" + String(ats_count) +
                    ",\"errors\":" + String(ats_errors) + "}");
  });
}
