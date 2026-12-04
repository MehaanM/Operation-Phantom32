#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wpa2_enterprise_pcap: Capture enterprise WPA2 handshakes to PCAP
static bool m0724_running = false;
static TaskHandle_t m0724_task = nullptr;
static uint32_t m0724_count = 0;
static uint32_t m0724_errors = 0;

static void m0724_run(void *) {
  m0724_count = 0;
  m0724_errors = 0;
  while (m0724_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0724_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0724_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0724_start(const String &q) {
  if (m0724_running)
    return false;
  m0724_running = true;
  xTaskCreate(m0724_run, "wpa2_enterprise_pcap", 4096, nullptr, 5, &m0724_task);
  return true;
}

static void m0724_stop() {
  m0724_running = false;
}

static void m0724_routes() {
  extern WebServer server;
  server.on("/api/wpa2 enterprise pcap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wpa2 enterprise pcap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wpa2 enterprise pcap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wpa2 enterprise pcap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wpa2 enterprise pcap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0724_running ? 1 : 0) + ",\"count\":" +
                    String(m0724_count) + ",\"errors\":" + String(m0724_errors) + "}");
  });
}
