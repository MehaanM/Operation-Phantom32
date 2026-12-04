#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fcs_corrupt: Inject frames with deliberately corrupted FCS
static bool fc2_running = false;
static TaskHandle_t fc2_task = nullptr;
static uint32_t fc2_count = 0;
static uint32_t fc2_errors = 0;

static void fc2_run(void *) {
  fc2_count = 0;
  fc2_errors = 0;
  while (fc2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fc2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fc2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fc2_start(const String &q) {
  if (fc2_running)
    return false;
  fc2_running = true;
  xTaskCreate(fc2_run, "fcs_corrupt", 4096, nullptr, 5, &fc2_task);
  return true;
}

static void fc2_stop() {
  fc2_running = false;
}

static void fc2_routes() {
  extern WebServer server;
  server.on("/api/fcs corrupt/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fcs corrupt", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fcs corrupt/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fcs corrupt");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fcs corrupt/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fc2_running ? 1 : 0) + ",\"count\":" + String(fc2_count) +
                    ",\"errors\":" + String(fc2_errors) + "}");
  });
}
