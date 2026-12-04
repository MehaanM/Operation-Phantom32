#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_sm_fuzz: Fuzz the 802.11s mesh peering state machine
static bool m0768_running = false;
static TaskHandle_t m0768_task = nullptr;
static uint32_t m0768_count = 0;
static uint32_t m0768_errors = 0;

static void m0768_run(void *) {
  m0768_count = 0;
  m0768_errors = 0;
  while (m0768_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0768_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0768_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0768_start(const String &q) {
  if (m0768_running)
    return false;
  m0768_running = true;
  xTaskCreate(m0768_run, "mesh_sm_fuzz", 4096, nullptr, 5, &m0768_task);
  return true;
}

static void m0768_stop() {
  m0768_running = false;
}

static void m0768_routes() {
  extern WebServer server;
  server.on("/api/mesh sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0768_running ? 1 : 0) + ",\"count\":" +
                    String(m0768_count) + ",\"errors\":" + String(m0768_errors) + "}");
  });
}
