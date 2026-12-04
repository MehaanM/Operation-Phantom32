#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_indexed: PCAP capture with per-frame index for fast seeking
static bool m0660_running = false;
static TaskHandle_t m0660_task = nullptr;
static uint32_t m0660_count = 0;
static uint32_t m0660_errors = 0;

static void m0660_run(void *) {
  m0660_count = 0;
  m0660_errors = 0;
  while (m0660_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0660_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0660_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0660_start(const String &q) {
  if (m0660_running)
    return false;
  m0660_running = true;
  xTaskCreate(m0660_run, "pcap_indexed", 4096, nullptr, 5, &m0660_task);
  return true;
}

static void m0660_stop() {
  m0660_running = false;
}

static void m0660_routes() {
  extern WebServer server;
  server.on("/api/pcap indexed/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap indexed", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap indexed/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap indexed");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap indexed/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0660_running ? 1 : 0) + ",\"count\":" +
                    String(m0660_count) + ",\"errors\":" + String(m0660_errors) + "}");
  });
}
