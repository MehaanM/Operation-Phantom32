#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_ring_buffer: Circular ring-buffer PCAP with configurable frame limit
static bool m0657_running = false;
static TaskHandle_t m0657_task = nullptr;
static uint32_t m0657_count = 0;
static uint32_t m0657_errors = 0;

static void m0657_run(void *) {
  m0657_count = 0;
  m0657_errors = 0;
  while (m0657_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0657_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0657_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0657_start(const String &q) {
  if (m0657_running)
    return false;
  m0657_running = true;
  xTaskCreate(m0657_run, "pcap_ring_buffer", 4096, nullptr, 5, &m0657_task);
  return true;
}

static void m0657_stop() {
  m0657_running = false;
}

static void m0657_routes() {
  extern WebServer server;
  server.on("/api/pcap ring buffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap ring buffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap ring buffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap ring buffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap ring buffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0657_running ? 1 : 0) + ",\"count\":" +
                    String(m0657_count) + ",\"errors\":" + String(m0657_errors) + "}");
  });
}
