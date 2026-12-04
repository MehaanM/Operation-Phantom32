#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// hart_sniffer: HART protocol sniffer via UART
static bool hs_running = false;
static TaskHandle_t hs_task = nullptr;
static uint32_t hs_count = 0;
static uint32_t hs_errors = 0;

static void hs_run(void *) {
  hs_count = 0;
  hs_errors = 0;
  while (hs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hs_start(const String &q) {
  if (hs_running)
    return false;
  hs_running = true;
  xTaskCreate(hs_run, "hart_sniffer", 4096, nullptr, 5, &hs_task);
  return true;
}

static void hs_stop() {
  hs_running = false;
}

static void hs_routes() {
  extern WebServer server;
  server.on("/api/hart sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("hart sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/hart sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("hart sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/hart sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hs_running ? 1 : 0) + ",\"count\":" + String(hs_count) +
                    ",\"errors\":" + String(hs_errors) + "}");
  });
}
