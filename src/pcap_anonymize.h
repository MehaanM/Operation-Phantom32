#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_anonymize: Anonymize MAC addresses in a PCAP file
static bool m0668_running = false;
static TaskHandle_t m0668_task = nullptr;
static uint32_t m0668_count = 0;
static uint32_t m0668_errors = 0;

static void m0668_run(void *) {
  m0668_count = 0;
  m0668_errors = 0;
  while (m0668_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0668_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0668_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0668_start(const String &q) {
  if (m0668_running)
    return false;
  m0668_running = true;
  xTaskCreate(m0668_run, "pcap_anonymize", 4096, nullptr, 5, &m0668_task);
  return true;
}

static void m0668_stop() {
  m0668_running = false;
}

static void m0668_routes() {
  extern WebServer server;
  server.on("/api/pcap anonymize/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap anonymize", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap anonymize/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap anonymize");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap anonymize/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0668_running ? 1 : 0) + ",\"count\":" +
                    String(m0668_count) + ",\"errors\":" + String(m0668_errors) + "}");
  });
}
