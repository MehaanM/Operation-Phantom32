#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// thread_pcap_writer: Write Thread 802.15.4 captures to PCAP files
static bool m0824_running = false;
static TaskHandle_t m0824_task = nullptr;
static uint32_t m0824_count = 0;
static uint32_t m0824_errors = 0;

static void m0824_run(void *) {
  m0824_count = 0;
  m0824_errors = 0;
  while (m0824_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0824_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0824_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0824_start(const String &q) {
  if (m0824_running)
    return false;
  m0824_running = true;
  xTaskCreate(m0824_run, "thread_pcap_writer", 4096, nullptr, 5, &m0824_task);
  return true;
}

static void m0824_stop() {
  m0824_running = false;
}

static void m0824_routes() {
  extern WebServer server;
  server.on("/api/thread pcap writer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("thread pcap writer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/thread pcap writer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("thread pcap writer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/thread pcap writer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0824_running ? 1 : 0) + ",\"count\":" +
                    String(m0824_count) + ",\"errors\":" + String(m0824_errors) + "}");
  });
}
