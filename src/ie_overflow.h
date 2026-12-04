#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ie_overflow: Inject IE fields with length values exceeding buffer bounds
static bool io_running = false;
static TaskHandle_t io_task = nullptr;
static uint32_t io_count = 0;
static uint32_t io_errors = 0;

static void io_run(void *) {
  io_count = 0;
  io_errors = 0;
  while (io_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    io_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  io_task = nullptr;
  vTaskDelete(nullptr);
}

static bool io_start(const String &q) {
  if (io_running)
    return false;
  io_running = true;
  xTaskCreate(io_run, "ie_overflow", 4096, nullptr, 5, &io_task);
  return true;
}

static void io_stop() {
  io_running = false;
}

static void io_routes() {
  extern WebServer server;
  server.on("/api/ie overflow/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ie overflow", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ie overflow/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ie overflow");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ie overflow/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(io_running ? 1 : 0) + ",\"count\":" + String(io_count) +
                    ",\"errors\":" + String(io_errors) + "}");
  });
}
