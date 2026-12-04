#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_exporter_adv: Advanced PCAP export with filtering and annotation
static bool pea_running = false;
static TaskHandle_t pea_task = nullptr;
static uint32_t pea_count = 0;
static uint32_t pea_errors = 0;

static void pea_run(void *) {
  pea_count = 0;
  pea_errors = 0;
  while (pea_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pea_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pea_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pea_start(const String &q) {
  if (pea_running)
    return false;
  pea_running = true;
  xTaskCreate(pea_run, "pcap_exporter_adv", 4096, nullptr, 5, &pea_task);
  return true;
}

static void pea_stop() {
  pea_running = false;
}

static void pea_routes() {
  extern WebServer server;
  server.on("/api/pcap exporter adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap exporter adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap exporter adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap exporter adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap exporter adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pea_running ? 1 : 0) + ",\"count\":" + String(pea_count) +
                    ",\"errors\":" + String(pea_errors) + "}");
  });
}
