#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_grep: Search PCAP content for byte patterns or frame fields
static bool m0666_running = false;
static TaskHandle_t m0666_task = nullptr;
static uint32_t m0666_count = 0;
static uint32_t m0666_errors = 0;

static void m0666_run(void *) {
  m0666_count = 0;
  m0666_errors = 0;
  while (m0666_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0666_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0666_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0666_start(const String &q) {
  if (m0666_running)
    return false;
  m0666_running = true;
  xTaskCreate(m0666_run, "pcap_grep", 4096, nullptr, 5, &m0666_task);
  return true;
}

static void m0666_stop() {
  m0666_running = false;
}

static void m0666_routes() {
  extern WebServer server;
  server.on("/api/pcap grep/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap grep", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap grep/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap grep");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap grep/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0666_running ? 1 : 0) + ",\"count\":" +
                    String(m0666_count) + ",\"errors\":" + String(m0666_errors) + "}");
  });
}
