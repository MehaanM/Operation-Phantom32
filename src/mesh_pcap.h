#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mesh_pcap: Dedicated PCAP writer for 802.11s mesh traffic
static bool mp_running = false;
static TaskHandle_t mp_task = nullptr;
static uint32_t mp_count = 0;
static uint32_t mp_errors = 0;

static void mp_run(void *) {
  mp_count = 0;
  mp_errors = 0;
  while (mp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mp_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mp_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mp_start(const String &q) {
  if (mp_running)
    return false;
  mp_running = true;
  xTaskCreate(mp_run, "mesh_pcap", 4096, nullptr, 5, &mp_task);
  return true;
}

static void mp_stop() {
  mp_running = false;
}

static void mp_routes() {
  extern WebServer server;
  server.on("/api/mesh pcap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mesh pcap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mesh pcap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mesh pcap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mesh pcap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mp_running ? 1 : 0) + ",\"count\":" + String(mp_count) +
                    ",\"errors\":" + String(mp_errors) + "}");
  });
}
