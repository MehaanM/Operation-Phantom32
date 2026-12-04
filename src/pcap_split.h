#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_split: Split PCAP files at configurable size or time intervals
static bool m0662_running = false;
static TaskHandle_t m0662_task = nullptr;
static uint32_t m0662_count = 0;
static uint32_t m0662_errors = 0;

static void m0662_run(void *) {
  m0662_count = 0;
  m0662_errors = 0;
  while (m0662_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0662_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0662_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0662_start(const String &q) {
  if (m0662_running)
    return false;
  m0662_running = true;
  xTaskCreate(m0662_run, "pcap_split", 4096, nullptr, 5, &m0662_task);
  return true;
}

static void m0662_stop() {
  m0662_running = false;
}

static void m0662_routes() {
  extern WebServer server;
  server.on("/api/pcap split/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap split", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap split/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap split");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap split/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0662_running ? 1 : 0) + ",\"count\":" +
                    String(m0662_count) + ",\"errors\":" + String(m0662_errors) + "}");
  });
}
