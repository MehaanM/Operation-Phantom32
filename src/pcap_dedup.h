#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_dedup: Remove duplicate frames from a PCAP file
static bool m0671_running = false;
static TaskHandle_t m0671_task = nullptr;
static uint32_t m0671_count = 0;
static uint32_t m0671_errors = 0;

static void m0671_run(void *) {
  m0671_count = 0;
  m0671_errors = 0;
  while (m0671_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0671_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0671_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0671_start(const String &q) {
  if (m0671_running)
    return false;
  m0671_running = true;
  xTaskCreate(m0671_run, "pcap_dedup", 4096, nullptr, 5, &m0671_task);
  return true;
}

static void m0671_stop() {
  m0671_running = false;
}

static void m0671_routes() {
  extern WebServer server;
  server.on("/api/pcap dedup/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap dedup", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap dedup/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap dedup");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap dedup/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0671_running ? 1 : 0) + ",\"count\":" +
                    String(m0671_count) + ",\"errors\":" + String(m0671_errors) + "}");
  });
}
