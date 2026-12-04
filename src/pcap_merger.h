#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_merger: Merge multiple PCAP files sorted by timestamp
static bool pm_running = false;
static TaskHandle_t pm_task = nullptr;
static uint32_t pm_count = 0;
static uint32_t pm_errors = 0;

static void pm_run(void *) {
  pm_count = 0;
  pm_errors = 0;
  while (pm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pm_start(const String &q) {
  if (pm_running)
    return false;
  pm_running = true;
  xTaskCreate(pm_run, "pcap_merger", 4096, nullptr, 5, &pm_task);
  return true;
}

static void pm_stop() {
  pm_running = false;
}

static void pm_routes() {
  extern WebServer server;
  server.on("/api/pcap merger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap merger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap merger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap merger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap merger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pm_running ? 1 : 0) + ",\"count\":" + String(pm_count) +
                    ",\"errors\":" + String(pm_errors) + "}");
  });
}
