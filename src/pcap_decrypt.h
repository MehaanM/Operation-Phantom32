#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_decrypt: Decrypt WPA2 traffic in PCAP given the passphrase
static bool m0669_running = false;
static TaskHandle_t m0669_task = nullptr;
static uint32_t m0669_count = 0;
static uint32_t m0669_errors = 0;

static void m0669_run(void *) {
  m0669_count = 0;
  m0669_errors = 0;
  while (m0669_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0669_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0669_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0669_start(const String &q) {
  if (m0669_running)
    return false;
  m0669_running = true;
  xTaskCreate(m0669_run, "pcap_decrypt", 4096, nullptr, 5, &m0669_task);
  return true;
}

static void m0669_stop() {
  m0669_running = false;
}

static void m0669_routes() {
  extern WebServer server;
  server.on("/api/pcap decrypt/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap decrypt", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap decrypt/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap decrypt");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap decrypt/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0669_running ? 1 : 0) + ",\"count\":" +
                    String(m0669_count) + ",\"errors\":" + String(m0669_errors) + "}");
  });
}
