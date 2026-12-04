#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enterprise_pcap: Dedicated PCAP writer for enterprise authentication traffic
static bool ep1_running = false;
static TaskHandle_t ep1_task = nullptr;
static uint32_t ep1_count = 0;
static uint32_t ep1_errors = 0;

static void ep1_run(void *) {
  ep1_count = 0;
  ep1_errors = 0;
  while (ep1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ep1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ep1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ep1_start(const String &q) {
  if (ep1_running)
    return false;
  ep1_running = true;
  xTaskCreate(ep1_run, "enterprise_pcap", 4096, nullptr, 5, &ep1_task);
  return true;
}

static void ep1_stop() {
  ep1_running = false;
}

static void ep1_routes() {
  extern WebServer server;
  server.on("/api/enterprise pcap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enterprise pcap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enterprise pcap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enterprise pcap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enterprise pcap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ep1_running ? 1 : 0) + ",\"count\":" + String(ep1_count) +
                    ",\"errors\":" + String(ep1_errors) + "}");
  });
}
