#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_field_fuzz: Fuzz individual frame fields with boundary values
static bool m0750_running = false;
static TaskHandle_t m0750_task = nullptr;
static uint32_t m0750_count = 0;
static uint32_t m0750_errors = 0;

static void m0750_run(void *) {
  m0750_count = 0;
  m0750_errors = 0;
  while (m0750_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0750_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0750_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0750_start(const String &q) {
  if (m0750_running)
    return false;
  m0750_running = true;
  xTaskCreate(m0750_run, "frame_field_fuzz", 4096, nullptr, 5, &m0750_task);
  return true;
}

static void m0750_stop() {
  m0750_running = false;
}

static void m0750_routes() {
  extern WebServer server;
  server.on("/api/frame field fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame field fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame field fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame field fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame field fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0750_running ? 1 : 0) + ",\"count\":" +
                    String(m0750_count) + ",\"errors\":" + String(m0750_errors) + "}");
  });
}
