#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_sort: Sort PCAP frames by timestamp
static bool m0672_running = false;
static TaskHandle_t m0672_task = nullptr;
static uint32_t m0672_count = 0;
static uint32_t m0672_errors = 0;

static void m0672_run(void *) {
  m0672_count = 0;
  m0672_errors = 0;
  while (m0672_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0672_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0672_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0672_start(const String &q) {
  if (m0672_running)
    return false;
  m0672_running = true;
  xTaskCreate(m0672_run, "pcap_sort", 4096, nullptr, 5, &m0672_task);
  return true;
}

static void m0672_stop() {
  m0672_running = false;
}

static void m0672_routes() {
  extern WebServer server;
  server.on("/api/pcap sort/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap sort", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap sort/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap sort");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap sort/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0672_running ? 1 : 0) + ",\"count\":" +
                    String(m0672_count) + ",\"errors\":" + String(m0672_errors) + "}");
  });
}
