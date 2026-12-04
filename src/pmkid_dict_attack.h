#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmkid_dict_attack: Dictionary attack on captured PMKIDs
static bool pda_running = false;
static TaskHandle_t pda_task = nullptr;
static uint32_t pda_count = 0;
static uint32_t pda_errors = 0;

static void pda_run(void *) {
  pda_count = 0;
  pda_errors = 0;
  while (pda_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pda_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pda_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pda_start(const String &q) {
  if (pda_running)
    return false;
  pda_running = true;
  xTaskCreate(pda_run, "pmkid_dict_attack", 4096, nullptr, 5, &pda_task);
  return true;
}

static void pda_stop() {
  pda_running = false;
}

static void pda_routes() {
  extern WebServer server;
  server.on("/api/pmkid dict attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmkid dict attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmkid dict attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmkid dict attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmkid dict attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pda_running ? 1 : 0) + ",\"count\":" + String(pda_count) +
                    ",\"errors\":" + String(pda_errors) + "}");
  });
}
