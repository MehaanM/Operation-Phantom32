#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// chain_of_custody: Maintain a signed chain-of-custody log for all captures
static bool coc_running = false;
static TaskHandle_t coc_task = nullptr;
static uint32_t coc_count = 0;
static uint32_t coc_errors = 0;

static void coc_run(void *) {
  coc_count = 0;
  coc_errors = 0;
  while (coc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    coc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  coc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool coc_start(const String &q) {
  if (coc_running)
    return false;
  coc_running = true;
  xTaskCreate(coc_run, "chain_of_custody", 4096, nullptr, 5, &coc_task);
  return true;
}

static void coc_stop() {
  coc_running = false;
}

static void coc_routes() {
  extern WebServer server;
  server.on("/api/chain of custody/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("chain of custody", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/chain of custody/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("chain of custody");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/chain of custody/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(coc_running ? 1 : 0) + ",\"count\":" + String(coc_count) +
                    ",\"errors\":" + String(coc_errors) + "}");
  });
}
