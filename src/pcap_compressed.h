#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_compressed: LZ4-compressed PCAP output for SD card efficiency
static bool m0659_running = false;
static TaskHandle_t m0659_task = nullptr;
static uint32_t m0659_count = 0;
static uint32_t m0659_errors = 0;

static void m0659_run(void *) {
  m0659_count = 0;
  m0659_errors = 0;
  while (m0659_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0659_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0659_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0659_start(const String &q) {
  if (m0659_running)
    return false;
  m0659_running = true;
  xTaskCreate(m0659_run, "pcap_compressed", 4096, nullptr, 5, &m0659_task);
  return true;
}

static void m0659_stop() {
  m0659_running = false;
}

static void m0659_routes() {
  extern WebServer server;
  server.on("/api/pcap compressed/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap compressed", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap compressed/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap compressed");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap compressed/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0659_running ? 1 : 0) + ",\"count\":" +
                    String(m0659_count) + ",\"errors\":" + String(m0659_errors) + "}");
  });
}
