#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_sniffer: Passive Thread/IEEE 802.15.4 traffic sniffer
static bool m0816_running = false;
static TaskHandle_t m0816_task = nullptr;
static uint32_t m0816_count = 0;
static uint32_t m0816_errors = 0;

static void m0816_run(void *) {
  m0816_count = 0;
  m0816_errors = 0;
  while (m0816_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0816_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0816_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0816_start(const String &q) {
  if (m0816_running)
    return false;
  m0816_running = true;
  xTaskCreate(m0816_run, "thread_sniffer", 4096, nullptr, 5, &m0816_task);
  return true;
}

static void m0816_stop() {
  m0816_running = false;
}

static void m0816_routes() {
  extern WebServer server;
  server.on("/api/thread sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0816_running ? 1 : 0) + ",\"count\":" +
                    String(m0816_count) + ",\"errors\":" + String(m0816_errors) + "}");
  });
}
