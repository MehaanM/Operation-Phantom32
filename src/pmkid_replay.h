#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmkid_replay: Replay captured PMKID-bearing EAPOL frames
static bool pr1_running = false;
static TaskHandle_t pr1_task = nullptr;
static uint32_t pr1_count = 0;
static uint32_t pr1_errors = 0;

static void pr1_run(void *) {
  pr1_count = 0;
  pr1_errors = 0;
  while (pr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pr1_start(const String &q) {
  if (pr1_running)
    return false;
  pr1_running = true;
  xTaskCreate(pr1_run, "pmkid_replay", 4096, nullptr, 5, &pr1_task);
  return true;
}

static void pr1_stop() {
  pr1_running = false;
}

static void pr1_routes() {
  extern WebServer server;
  server.on("/api/pmkid replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmkid replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmkid replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmkid replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmkid replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pr1_running ? 1 : 0) + ",\"count\":" + String(pr1_count) +
                    ",\"errors\":" + String(pr1_errors) + "}");
  });
}
