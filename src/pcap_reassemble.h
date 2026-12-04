#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_reassemble: Reassemble fragmented frames in PCAP
static bool m0670_running = false;
static TaskHandle_t m0670_task = nullptr;
static uint32_t m0670_count = 0;
static uint32_t m0670_errors = 0;

static void m0670_run(void *) {
  m0670_count = 0;
  m0670_errors = 0;
  while (m0670_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0670_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0670_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0670_start(const String &q) {
  if (m0670_running)
    return false;
  m0670_running = true;
  xTaskCreate(m0670_run, "pcap_reassemble", 4096, nullptr, 5, &m0670_task);
  return true;
}

static void m0670_stop() {
  m0670_running = false;
}

static void m0670_routes() {
  extern WebServer server;
  server.on("/api/pcap reassemble/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap reassemble", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap reassemble/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap reassemble");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap reassemble/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0670_running ? 1 : 0) + ",\"count\":" +
                    String(m0670_count) + ",\"errors\":" + String(m0670_errors) + "}");
  });
}
