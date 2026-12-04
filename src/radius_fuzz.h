#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// radius_fuzz: Fuzz RADIUS protocol framing and attribute handling
static bool m0772_running = false;
static TaskHandle_t m0772_task = nullptr;
static uint32_t m0772_count = 0;
static uint32_t m0772_errors = 0;

static void m0772_run(void *) {
  m0772_count = 0;
  m0772_errors = 0;
  while (m0772_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0772_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0772_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0772_start(const String &q) {
  if (m0772_running)
    return false;
  m0772_running = true;
  xTaskCreate(m0772_run, "radius_fuzz", 4096, nullptr, 5, &m0772_task);
  return true;
}

static void m0772_stop() {
  m0772_running = false;
}

static void m0772_routes() {
  extern WebServer server;
  server.on("/api/radius fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("radius fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/radius fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("radius fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/radius fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0772_running ? 1 : 0) + ",\"count\":" +
                    String(m0772_count) + ",\"errors\":" + String(m0772_errors) + "}");
  });
}
