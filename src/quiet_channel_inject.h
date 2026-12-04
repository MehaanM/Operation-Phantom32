#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// quiet_channel_inject: Inject Quiet Channel report action frames
static bool m0656_running = false;
static TaskHandle_t m0656_task = nullptr;
static uint32_t m0656_count = 0;
static uint32_t m0656_errors = 0;

static void m0656_run(void *) {
  m0656_count = 0;
  m0656_errors = 0;
  while (m0656_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0656_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0656_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0656_start(const String &q) {
  if (m0656_running)
    return false;
  m0656_running = true;
  xTaskCreate(m0656_run, "quiet_channel_inject", 4096, nullptr, 5, &m0656_task);
  return true;
}

static void m0656_stop() {
  m0656_running = false;
}

static void m0656_routes() {
  extern WebServer server;
  server.on("/api/quiet channel inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("quiet channel inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/quiet channel inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("quiet channel inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/quiet channel inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0656_running ? 1 : 0) + ",\"count\":" +
                    String(m0656_count) + ",\"errors\":" + String(m0656_errors) + "}");
  });
}
