#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// extended_channel_inject: Inject Extended Channel Switch announcements
static bool m0645_running = false;
static TaskHandle_t m0645_task = nullptr;
static uint32_t m0645_count = 0;
static uint32_t m0645_errors = 0;

static void m0645_run(void *) {
  m0645_count = 0;
  m0645_errors = 0;
  while (m0645_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0645_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0645_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0645_start(const String &q) {
  if (m0645_running)
    return false;
  m0645_running = true;
  xTaskCreate(m0645_run, "extended_channel_inject", 4096, nullptr, 5, &m0645_task);
  return true;
}

static void m0645_stop() {
  m0645_running = false;
}

static void m0645_routes() {
  extern WebServer server;
  server.on("/api/extended channel inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("extended channel inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/extended channel inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("extended channel inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/extended channel inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0645_running ? 1 : 0) + ",\"count\":" +
                    String(m0645_count) + ",\"errors\":" + String(m0645_errors) + "}");
  });
}
