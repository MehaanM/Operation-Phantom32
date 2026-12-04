#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uart_logger: Log all network events to a secondary UART port
static bool ul_running = false;
static TaskHandle_t ul_task = nullptr;
static uint32_t ul_count = 0;
static uint32_t ul_errors = 0;

static void ul_run(void *) {
  ul_count = 0;
  ul_errors = 0;
  while (ul_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ul_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ul_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ul_start(const String &q) {
  if (ul_running)
    return false;
  ul_running = true;
  xTaskCreate(ul_run, "uart_logger", 4096, nullptr, 5, &ul_task);
  return true;
}

static void ul_stop() {
  ul_running = false;
}

static void ul_routes() {
  extern WebServer server;
  server.on("/api/uart logger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uart logger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uart logger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uart logger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uart logger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ul_running ? 1 : 0) + ",\"count\":" + String(ul_count) +
                    ",\"errors\":" + String(ul_errors) + "}");
  });
}
