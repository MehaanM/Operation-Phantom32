#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uart_inject: Inject commands from a secondary UART port
static bool ui_running = false;
static TaskHandle_t ui_task = nullptr;
static uint32_t ui_count = 0;
static uint32_t ui_errors = 0;

static void ui_run(void *) {
  ui_count = 0;
  ui_errors = 0;
  while (ui_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ui_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ui_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ui_start(const String &q) {
  if (ui_running)
    return false;
  ui_running = true;
  xTaskCreate(ui_run, "uart_inject", 4096, nullptr, 5, &ui_task);
  return true;
}

static void ui_stop() {
  ui_running = false;
}

static void ui_routes() {
  extern WebServer server;
  server.on("/api/uart inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uart inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uart inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uart inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uart inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ui_running ? 1 : 0) + ",\"count\":" + String(ui_count) +
                    ",\"errors\":" + String(ui_errors) + "}");
  });
}
