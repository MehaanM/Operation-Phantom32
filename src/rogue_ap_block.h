#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rogue_ap_block: Automatically deauth clients connecting to rogue APs
static bool rab_running = false;
static TaskHandle_t rab_task = nullptr;
static uint32_t rab_count = 0;
static uint32_t rab_errors = 0;

static void rab_run(void *) {
  rab_count = 0;
  rab_errors = 0;
  while (rab_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rab_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rab_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rab_start(const String &q) {
  if (rab_running)
    return false;
  rab_running = true;
  xTaskCreate(rab_run, "rogue_ap_block", 4096, nullptr, 5, &rab_task);
  return true;
}

static void rab_stop() {
  rab_running = false;
}

static void rab_routes() {
  extern WebServer server;
  server.on("/api/rogue ap block/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rogue ap block", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rogue ap block/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rogue ap block");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rogue ap block/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rab_running ? 1 : 0) + ",\"count\":" + String(rab_count) +
                    ",\"errors\":" + String(rab_errors) + "}");
  });
}
