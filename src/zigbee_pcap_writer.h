#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_pcap_writer: Write Zigbee 802.15.4 captures to PCAP files
static bool m0858_running = false;
static TaskHandle_t m0858_task = nullptr;
static uint32_t m0858_count = 0;
static uint32_t m0858_errors = 0;

static void m0858_run(void *) {
  m0858_count = 0;
  m0858_errors = 0;
  while (m0858_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0858_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0858_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0858_start(const String &q) {
  if (m0858_running)
    return false;
  m0858_running = true;
  xTaskCreate(m0858_run, "zigbee_pcap_writer", 4096, nullptr, 5, &m0858_task);
  return true;
}

static void m0858_stop() {
  m0858_running = false;
}

static void m0858_routes() {
  extern WebServer server;
  server.on("/api/zigbee pcap writer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zigbee pcap writer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee pcap writer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zigbee pcap writer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee pcap writer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0858_running ? 1 : 0) + ",\"count\":" +
                    String(m0858_count) + ",\"errors\":" + String(m0858_errors) + "}");
  });
}
