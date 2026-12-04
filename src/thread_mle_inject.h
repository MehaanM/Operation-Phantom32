#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_mle_inject: Inject Thread MLE management frames
static bool m0821_running = false;
static TaskHandle_t m0821_task = nullptr;
static uint32_t m0821_count = 0;
static uint32_t m0821_errors = 0;

static void m0821_run(void *) {
  m0821_count = 0;
  m0821_errors = 0;
  while (m0821_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0821_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0821_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0821_start(const String &q) {
  if (m0821_running)
    return false;
  m0821_running = true;
  xTaskCreate(m0821_run, "thread_mle_inject", 4096, nullptr, 5, &m0821_task);
  return true;
}

static void m0821_stop() {
  m0821_running = false;
}

static void m0821_routes() {
  extern WebServer server;
  server.on("/api/thread mle inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread mle inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread mle inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread mle inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread mle inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0821_running ? 1 : 0) + ",\"count\":" +
                    String(m0821_count) + ",\"errors\":" + String(m0821_errors) + "}");
  });
}
