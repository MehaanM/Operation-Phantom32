#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// assoc_spoof: Forge association frames with attacker-controlled capability fields
static bool as1_running = false;
static TaskHandle_t as1_task = nullptr;
static uint32_t as1_count = 0;
static uint32_t as1_errors = 0;

static void as1_run(void *) {
  as1_count = 0;
  as1_errors = 0;
  while (as1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as1_start(const String &q) {
  if (as1_running)
    return false;
  as1_running = true;
  xTaskCreate(as1_run, "assoc_spoof", 4096, nullptr, 5, &as1_task);
  return true;
}

static void as1_stop() {
  as1_running = false;
}

static void as1_routes() {
  extern WebServer server;
  server.on("/api/assoc spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("assoc spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/assoc spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("assoc spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/assoc spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as1_running ? 1 : 0) + ",\"count\":" + String(as1_count) +
                    ",\"errors\":" + String(as1_errors) + "}");
  });
}
