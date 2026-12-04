#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_summary: Generate a human-readable summary of a PCAP file
static bool m0674_running = false;
static TaskHandle_t m0674_task = nullptr;
static uint32_t m0674_count = 0;
static uint32_t m0674_errors = 0;

static void m0674_run(void *) {
  m0674_count = 0;
  m0674_errors = 0;
  while (m0674_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0674_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0674_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0674_start(const String &q) {
  if (m0674_running)
    return false;
  m0674_running = true;
  xTaskCreate(m0674_run, "pcap_summary", 4096, nullptr, 5, &m0674_task);
  return true;
}

static void m0674_stop() {
  m0674_running = false;
}

static void m0674_routes() {
  extern WebServer server;
  server.on("/api/pcap summary/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap summary", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap summary/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap summary");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap summary/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0674_running ? 1 : 0) + ",\"count\":" +
                    String(m0674_count) + ",\"errors\":" + String(m0674_errors) + "}");
  });
}
