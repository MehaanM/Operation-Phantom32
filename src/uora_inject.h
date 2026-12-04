#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uora_inject: Inject UORA (Uplink OFDMA Random Access) trigger frames
static bool ui2_running = false;
static TaskHandle_t ui2_task = nullptr;
static uint32_t ui2_count = 0;
static uint32_t ui2_errors = 0;

static void ui2_run(void *) {
  ui2_count = 0;
  ui2_errors = 0;
  while (ui2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ui2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ui2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ui2_start(const String &q) {
  if (ui2_running)
    return false;
  ui2_running = true;
  xTaskCreate(ui2_run, "uora_inject", 4096, nullptr, 5, &ui2_task);
  return true;
}

static void ui2_stop() {
  ui2_running = false;
}

static void ui2_routes() {
  extern WebServer server;
  server.on("/api/uora inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uora inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uora inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uora inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uora inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ui2_running ? 1 : 0) + ",\"count\":" + String(ui2_count) +
                    ",\"errors\":" + String(ui2_errors) + "}");
  });
}
