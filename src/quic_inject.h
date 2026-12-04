#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// quic_inject: Inject crafted QUIC packets into observed flows
static bool c3_001_running = false;
static TaskHandle_t c3_001_task = nullptr;
static uint32_t c3_001_count = 0;
static uint32_t c3_001_errors = 0;

static void c3_001_run(void *) {
  c3_001_count = 0;
  c3_001_errors = 0;
  while (c3_001_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_001_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_001_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_001_start(const String &q) {
  if (c3_001_running)
    return false;
  c3_001_running = true;
  xTaskCreate(c3_001_run, "quic_inject", 4096, nullptr, 5, &c3_001_task);
  return true;
}

static void c3_001_stop() {
  c3_001_running = false;
}

static void c3_001_routes() {
  extern WebServer server;
  server.on("/api/quic inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("quic inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/quic inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("quic inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/quic inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_001_running ? 1 : 0) + ",\"count\":" +
                    String(c3_001_count) + ",\"errors\":" + String(c3_001_errors) + "}");
  });
}
