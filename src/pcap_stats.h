#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_stats: Per-frame-type statistics from a PCAP file
static bool m0665_running = false;
static TaskHandle_t m0665_task = nullptr;
static uint32_t m0665_count = 0;
static uint32_t m0665_errors = 0;

static void m0665_run(void *) {
  m0665_count = 0;
  m0665_errors = 0;
  while (m0665_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0665_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0665_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0665_start(const String &q) {
  if (m0665_running)
    return false;
  m0665_running = true;
  xTaskCreate(m0665_run, "pcap_stats", 4096, nullptr, 5, &m0665_task);
  return true;
}

static void m0665_stop() {
  m0665_running = false;
}

static void m0665_routes() {
  extern WebServer server;
  server.on("/api/pcap stats/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap stats", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap stats/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap stats");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap stats/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0665_running ? 1 : 0) + ",\"count\":" +
                    String(m0665_count) + ",\"errors\":" + String(m0665_errors) + "}");
  });
}
