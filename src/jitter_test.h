#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// jitter_test: Jitter measurement across a series of probe exchanges
static bool jt_running = false;
static TaskHandle_t jt_task = nullptr;
static uint32_t jt_count = 0;
static uint32_t jt_errors = 0;

static void jt_run(void *) {
  jt_count = 0;
  jt_errors = 0;
  while (jt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    jt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  jt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool jt_start(const String &q) {
  if (jt_running)
    return false;
  jt_running = true;
  xTaskCreate(jt_run, "jitter_test", 4096, nullptr, 5, &jt_task);
  return true;
}

static void jt_stop() {
  jt_running = false;
}

static void jt_routes() {
  extern WebServer server;
  server.on("/api/jitter test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("jitter test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/jitter test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("jitter test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/jitter test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(jt_running ? 1 : 0) + ",\"count\":" + String(jt_count) +
                    ",\"errors\":" + String(jt_errors) + "}");
  });
}
