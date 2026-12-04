#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// nan_sm_fuzz: Fuzz the NAN Service Discovery state machine
static bool m0770_running = false;
static TaskHandle_t m0770_task = nullptr;
static uint32_t m0770_count = 0;
static uint32_t m0770_errors = 0;

static void m0770_run(void *) {
  m0770_count = 0;
  m0770_errors = 0;
  while (m0770_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0770_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0770_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0770_start(const String &q) {
  if (m0770_running)
    return false;
  m0770_running = true;
  xTaskCreate(m0770_run, "nan_sm_fuzz", 4096, nullptr, 5, &m0770_task);
  return true;
}

static void m0770_stop() {
  m0770_running = false;
}

static void m0770_routes() {
  extern WebServer server;
  server.on("/api/nan sm fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("nan sm fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/nan sm fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("nan sm fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nan sm fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0770_running ? 1 : 0) + ",\"count\":" +
                    String(m0770_count) + ",\"errors\":" + String(m0770_errors) + "}");
  });
}
