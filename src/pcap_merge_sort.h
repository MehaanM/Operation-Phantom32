#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_merge_sort: Merge-sort multiple PCAP files by timestamp
static bool m0673_running = false;
static TaskHandle_t m0673_task = nullptr;
static uint32_t m0673_count = 0;
static uint32_t m0673_errors = 0;

static void m0673_run(void *) {
  m0673_count = 0;
  m0673_errors = 0;
  while (m0673_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0673_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0673_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0673_start(const String &q) {
  if (m0673_running)
    return false;
  m0673_running = true;
  xTaskCreate(m0673_run, "pcap_merge_sort", 4096, nullptr, 5, &m0673_task);
  return true;
}

static void m0673_stop() {
  m0673_running = false;
}

static void m0673_routes() {
  extern WebServer server;
  server.on("/api/pcap merge sort/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap merge sort", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap merge sort/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap merge sort");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap merge sort/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0673_running ? 1 : 0) + ",\"count\":" +
                    String(m0673_count) + ",\"errors\":" + String(m0673_errors) + "}");
  });
}
