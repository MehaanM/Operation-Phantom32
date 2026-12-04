#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_inject: Inject Thread MLE/COAP frames
static bool m0817_running = false;
static TaskHandle_t m0817_task = nullptr;
static uint32_t m0817_count = 0;
static uint32_t m0817_errors = 0;

static void m0817_run(void *) {
  m0817_count = 0;
  m0817_errors = 0;
  while (m0817_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0817_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0817_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0817_start(const String &q) {
  if (m0817_running)
    return false;
  m0817_running = true;
  xTaskCreate(m0817_run, "thread_inject", 4096, nullptr, 5, &m0817_task);
  return true;
}

static void m0817_stop() {
  m0817_running = false;
}

static void m0817_routes() {
  extern WebServer server;
  server.on("/api/thread inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0817_running ? 1 : 0) + ",\"count\":" +
                    String(m0817_count) + ",\"errors\":" + String(m0817_errors) + "}");
  });
}
