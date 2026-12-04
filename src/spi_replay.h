#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spi_replay: Replay captured SPI transactions
static bool sr2_running = false;
static TaskHandle_t sr2_task = nullptr;
static uint32_t sr2_count = 0;
static uint32_t sr2_errors = 0;

static void sr2_run(void *) {
  sr2_count = 0;
  sr2_errors = 0;
  while (sr2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sr2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sr2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sr2_start(const String &q) {
  if (sr2_running)
    return false;
  sr2_running = true;
  xTaskCreate(sr2_run, "spi_replay", 4096, nullptr, 5, &sr2_task);
  return true;
}

static void sr2_stop() {
  sr2_running = false;
}

static void sr2_routes() {
  extern WebServer server;
  server.on("/api/spi replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spi replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spi replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spi replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spi replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sr2_running ? 1 : 0) + ",\"count\":" + String(sr2_count) +
                    ",\"errors\":" + String(sr2_errors) + "}");
  });
}
