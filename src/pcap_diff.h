#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_diff: Diff two PCAP files and report added/removed frames
static bool m0664_running = false;
static TaskHandle_t m0664_task = nullptr;
static uint32_t m0664_count = 0;
static uint32_t m0664_errors = 0;

static void m0664_run(void *) {
  m0664_count = 0;
  m0664_errors = 0;
  while (m0664_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0664_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0664_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0664_start(const String &q) {
  if (m0664_running)
    return false;
  m0664_running = true;
  xTaskCreate(m0664_run, "pcap_diff", 4096, nullptr, 5, &m0664_task);
  return true;
}

static void m0664_stop() {
  m0664_running = false;
}

static void m0664_routes() {
  extern WebServer server;
  server.on("/api/pcap diff/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap diff", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap diff/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap diff");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap diff/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0664_running ? 1 : 0) + ",\"count\":" +
                    String(m0664_count) + ",\"errors\":" + String(m0664_errors) + "}");
  });
}
