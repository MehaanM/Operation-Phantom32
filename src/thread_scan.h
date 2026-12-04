#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_scan: Scan for 802.15.4 Thread network beacons
static bool m0815_running = false;
static TaskHandle_t m0815_task = nullptr;
static uint32_t m0815_count = 0;
static uint32_t m0815_errors = 0;

static void m0815_run(void *) {
  m0815_count = 0;
  m0815_errors = 0;
  while (m0815_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0815_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0815_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0815_start(const String &q) {
  if (m0815_running)
    return false;
  m0815_running = true;
  xTaskCreate(m0815_run, "thread_scan", 4096, nullptr, 5, &m0815_task);
  return true;
}

static void m0815_stop() {
  m0815_running = false;
}

static void m0815_routes() {
  extern WebServer server;
  server.on("/api/thread scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0815_running ? 1 : 0) + ",\"count\":" +
                    String(m0815_count) + ",\"errors\":" + String(m0815_errors) + "}");
  });
}
