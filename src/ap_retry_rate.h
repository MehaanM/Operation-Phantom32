#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_retry_rate: Track per-AP frame retry rate as a performance indicator
static bool m0702_running = false;
static TaskHandle_t m0702_task = nullptr;
static uint32_t m0702_count = 0;
static uint32_t m0702_errors = 0;

static void m0702_run(void *) {
  m0702_count = 0;
  m0702_errors = 0;
  while (m0702_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0702_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0702_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0702_start(const String &q) {
  if (m0702_running)
    return false;
  m0702_running = true;
  xTaskCreate(m0702_run, "ap_retry_rate", 4096, nullptr, 5, &m0702_task);
  return true;
}

static void m0702_stop() {
  m0702_running = false;
}

static void m0702_routes() {
  extern WebServer server;
  server.on("/api/ap retry rate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap retry rate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap retry rate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap retry rate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap retry rate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0702_running ? 1 : 0) + ",\"count\":" +
                    String(m0702_count) + ",\"errors\":" + String(m0702_errors) + "}");
  });
}
