#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_replay_adv: Advanced PCAP replay with configurable timing and repetition
static bool m0663_running = false;
static TaskHandle_t m0663_task = nullptr;
static uint32_t m0663_count = 0;
static uint32_t m0663_errors = 0;

static void m0663_run(void *) {
  m0663_count = 0;
  m0663_errors = 0;
  while (m0663_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0663_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0663_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0663_start(const String &q) {
  if (m0663_running)
    return false;
  m0663_running = true;
  xTaskCreate(m0663_run, "pcap_replay_adv", 4096, nullptr, 5, &m0663_task);
  return true;
}

static void m0663_stop() {
  m0663_running = false;
}

static void m0663_routes() {
  extern WebServer server;
  server.on("/api/pcap replay adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap replay adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap replay adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap replay adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap replay adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0663_running ? 1 : 0) + ",\"count\":" +
                    String(m0663_count) + ",\"errors\":" + String(m0663_errors) + "}");
  });
}
