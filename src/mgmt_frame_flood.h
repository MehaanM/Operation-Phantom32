#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mgmt_frame_flood: Generic management frame flood with rotating subtypes
static bool m0617_running = false;
static TaskHandle_t m0617_task = nullptr;
static uint32_t m0617_count = 0;
static uint32_t m0617_errors = 0;

static void m0617_run(void *) {
  m0617_count = 0;
  m0617_errors = 0;
  while (m0617_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0617_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0617_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0617_start(const String &q) {
  if (m0617_running)
    return false;
  m0617_running = true;
  xTaskCreate(m0617_run, "mgmt_frame_flood", 4096, nullptr, 5, &m0617_task);
  return true;
}

static void m0617_stop() {
  m0617_running = false;
}

static void m0617_routes() {
  extern WebServer server;
  server.on("/api/mgmt frame flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mgmt frame flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mgmt frame flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mgmt frame flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mgmt frame flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0617_running ? 1 : 0) + ",\"count\":" +
                    String(m0617_count) + ",\"errors\":" + String(m0617_errors) + "}");
  });
}
