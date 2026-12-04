#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_coap_inject: Inject CoAP frames targeting Thread device resources
static bool m0822_running = false;
static TaskHandle_t m0822_task = nullptr;
static uint32_t m0822_count = 0;
static uint32_t m0822_errors = 0;

static void m0822_run(void *) {
  m0822_count = 0;
  m0822_errors = 0;
  while (m0822_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0822_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0822_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0822_start(const String &q) {
  if (m0822_running)
    return false;
  m0822_running = true;
  xTaskCreate(m0822_run, "thread_coap_inject", 4096, nullptr, 5, &m0822_task);
  return true;
}

static void m0822_stop() {
  m0822_running = false;
}

static void m0822_routes() {
  extern WebServer server;
  server.on("/api/thread coap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread coap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread coap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread coap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread coap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0822_running ? 1 : 0) + ",\"count\":" +
                    String(m0822_count) + ",\"errors\":" + String(m0822_errors) + "}");
  });
}
