#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_pcap_writer: Write Z-Wave captures to PCAP files
static bool m0876_running = false;
static TaskHandle_t m0876_task = nullptr;
static uint32_t m0876_count = 0;
static uint32_t m0876_errors = 0;

static void m0876_run(void *) {
  m0876_count = 0;
  m0876_errors = 0;
  while (m0876_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0876_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0876_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0876_start(const String &q) {
  if (m0876_running)
    return false;
  m0876_running = true;
  xTaskCreate(m0876_run, "zwave_pcap_writer", 4096, nullptr, 5, &m0876_task);
  return true;
}

static void m0876_stop() {
  m0876_running = false;
}

static void m0876_routes() {
  extern WebServer server;
  server.on("/api/zwave pcap writer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave pcap writer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave pcap writer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave pcap writer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave pcap writer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0876_running ? 1 : 0) + ",\"count\":" +
                    String(m0876_count) + ",\"errors\":" + String(m0876_errors) + "}");
  });
}
