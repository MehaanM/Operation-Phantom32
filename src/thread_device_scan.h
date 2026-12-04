#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_device_scan: Enumerate Thread device roles: leader, router, child
static bool m0820_running = false;
static TaskHandle_t m0820_task = nullptr;
static uint32_t m0820_count = 0;
static uint32_t m0820_errors = 0;

static void m0820_run(void *) {
  m0820_count = 0;
  m0820_errors = 0;
  while (m0820_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0820_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0820_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0820_start(const String &q) {
  if (m0820_running)
    return false;
  m0820_running = true;
  xTaskCreate(m0820_run, "thread_device_scan", 4096, nullptr, 5, &m0820_task);
  return true;
}

static void m0820_stop() {
  m0820_running = false;
}

static void m0820_routes() {
  extern WebServer server;
  server.on("/api/thread device scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread device scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread device scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread device scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread device scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0820_running ? 1 : 0) + ",\"count\":" +
                    String(m0820_count) + ",\"errors\":" + String(m0820_errors) + "}");
  });
}
