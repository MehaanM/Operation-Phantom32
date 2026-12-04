#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_flood: Flood Thread network with spurious MLE discovery frames
static bool m0818_running = false;
static TaskHandle_t m0818_task = nullptr;
static uint32_t m0818_count = 0;
static uint32_t m0818_errors = 0;

static void m0818_run(void *) {
  m0818_count = 0;
  m0818_errors = 0;
  while (m0818_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0818_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0818_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0818_start(const String &q) {
  if (m0818_running)
    return false;
  m0818_running = true;
  xTaskCreate(m0818_run, "thread_flood", 4096, nullptr, 5, &m0818_task);
  return true;
}

static void m0818_stop() {
  m0818_running = false;
}

static void m0818_routes() {
  extern WebServer server;
  server.on("/api/thread flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0818_running ? 1 : 0) + ",\"count\":" +
                    String(m0818_count) + ",\"errors\":" + String(m0818_errors) + "}");
  });
}
