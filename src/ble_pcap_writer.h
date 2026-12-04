#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ble_pcap_writer: Write BLE captures to PCAP/PCAPNG files
static bool bpw_running = false;
static TaskHandle_t bpw_task = nullptr;
static uint32_t bpw_count = 0;
static uint32_t bpw_errors = 0;

static void bpw_run(void *) {
  bpw_count = 0;
  bpw_errors = 0;
  while (bpw_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bpw_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bpw_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bpw_start(const String &q) {
  if (bpw_running)
    return false;
  bpw_running = true;
  xTaskCreate(bpw_run, "ble_pcap_writer", 4096, nullptr, 5, &bpw_task);
  return true;
}

static void bpw_stop() {
  bpw_running = false;
}

static void bpw_routes() {
  extern WebServer server;
  server.on("/api/ble pcap writer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ble pcap writer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ble pcap writer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ble pcap writer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ble pcap writer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bpw_running ? 1 : 0) + ",\"count\":" + String(bpw_count) +
                    ",\"errors\":" + String(bpw_errors) + "}");
  });
}
