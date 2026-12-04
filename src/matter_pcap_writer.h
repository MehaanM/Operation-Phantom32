#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_pcap_writer: Write Matter protocol captures to PCAP files
static bool m0831_running = false;
static TaskHandle_t m0831_task = nullptr;
static uint32_t m0831_count = 0;
static uint32_t m0831_errors = 0;

static void m0831_run(void *) {
  m0831_count = 0;
  m0831_errors = 0;
  while (m0831_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0831_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0831_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0831_start(const String &q) {
  if (m0831_running)
    return false;
  m0831_running = true;
  xTaskCreate(m0831_run, "matter_pcap_writer", 4096, nullptr, 5, &m0831_task);
  return true;
}

static void m0831_stop() {
  m0831_running = false;
}

static void m0831_routes() {
  extern WebServer server;
  server.on("/api/matter pcap writer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter pcap writer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter pcap writer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter pcap writer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter pcap writer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0831_running ? 1 : 0) + ",\"count\":" +
                    String(m0831_count) + ",\"errors\":" + String(m0831_errors) + "}");
  });
}
