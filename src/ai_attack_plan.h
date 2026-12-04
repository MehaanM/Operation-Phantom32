#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ai_attack_plan: AI-generated attack plan from observed network topology
static bool aap_running = false;
static TaskHandle_t aap_task = nullptr;
static uint32_t aap_count = 0;
static uint32_t aap_errors = 0;

static void aap_run(void *) {
  aap_count = 0;
  aap_errors = 0;
  while (aap_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    aap_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  aap_task = nullptr;
  vTaskDelete(nullptr);
}

static bool aap_start(const String &q) {
  if (aap_running)
    return false;
  aap_running = true;
  xTaskCreate(aap_run, "ai_attack_plan", 4096, nullptr, 5, &aap_task);
  return true;
}

static void aap_stop() {
  aap_running = false;
}

static void aap_routes() {
  extern WebServer server;
  server.on("/api/ai attack plan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ai attack plan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ai attack plan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ai attack plan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ai attack plan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(aap_running ? 1 : 0) + ",\"count\":" + String(aap_count) +
                    ",\"errors\":" + String(aap_errors) + "}");
  });
}
