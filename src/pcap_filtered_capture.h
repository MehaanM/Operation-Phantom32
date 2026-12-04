#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_filtered_capture: PCAP capture with hardware-assisted frame filtering
static bool m0658_running = false;
static TaskHandle_t m0658_task = nullptr;
static uint32_t m0658_count = 0;
static uint32_t m0658_errors = 0;

static void m0658_run(void *) {
  m0658_count = 0;
  m0658_errors = 0;
  while (m0658_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0658_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0658_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0658_start(const String &q) {
  if (m0658_running)
    return false;
  m0658_running = true;
  xTaskCreate(m0658_run, "pcap_filtered_capture", 4096, nullptr, 5, &m0658_task);
  return true;
}

static void m0658_stop() {
  m0658_running = false;
}

static void m0658_routes() {
  extern WebServer server;
  server.on("/api/pcap filtered capture/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap filtered capture", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap filtered capture/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap filtered capture");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap filtered capture/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0658_running ? 1 : 0) + ",\"count\":" +
                    String(m0658_count) + ",\"errors\":" + String(m0658_errors) + "}");
  });
}
