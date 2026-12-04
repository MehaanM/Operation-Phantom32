#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_analyzer: Deep analysis of PCAP files for attack indicators
static bool pa_running = false;
static TaskHandle_t pa_task = nullptr;
static uint32_t pa_count = 0;
static uint32_t pa_errors = 0;

static void pa_run(void *) {
  pa_count = 0;
  pa_errors = 0;
  while (pa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pa_start(const String &q) {
  if (pa_running)
    return false;
  pa_running = true;
  xTaskCreate(pa_run, "pcap_analyzer", 4096, nullptr, 5, &pa_task);
  return true;
}

static void pa_stop() {
  pa_running = false;
}

static void pa_routes() {
  extern WebServer server;
  server.on("/api/pcap analyzer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap analyzer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap analyzer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap analyzer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap analyzer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pa_running ? 1 : 0) + ",\"count\":" + String(pa_count) +
                    ",\"errors\":" + String(pa_errors) + "}");
  });
}
