#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_annotated: PCAP capture with per-frame annotation and metadata
static bool m0661_running = false;
static TaskHandle_t m0661_task = nullptr;
static uint32_t m0661_count = 0;
static uint32_t m0661_errors = 0;

static void m0661_run(void *) {
  m0661_count = 0;
  m0661_errors = 0;
  while (m0661_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0661_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0661_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0661_start(const String &q) {
  if (m0661_running)
    return false;
  m0661_running = true;
  xTaskCreate(m0661_run, "pcap_annotated", 4096, nullptr, 5, &m0661_task);
  return true;
}

static void m0661_stop() {
  m0661_running = false;
}

static void m0661_routes() {
  extern WebServer server;
  server.on("/api/pcap annotated/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap annotated", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap annotated/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap annotated");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap annotated/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0661_running ? 1 : 0) + ",\"count\":" +
                    String(m0661_count) + ",\"errors\":" + String(m0661_errors) + "}");
  });
}
