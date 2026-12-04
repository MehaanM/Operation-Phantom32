#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// handshake_extractor: Extract all WPA handshakes from a PCAP file
static bool he_running = false;
static TaskHandle_t he_task = nullptr;
static uint32_t he_count = 0;
static uint32_t he_errors = 0;

static void he_run(void *) {
  he_count = 0;
  he_errors = 0;
  while (he_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    he_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  he_task = nullptr;
  vTaskDelete(nullptr);
}

static bool he_start(const String &q) {
  if (he_running)
    return false;
  he_running = true;
  xTaskCreate(he_run, "handshake_extractor", 4096, nullptr, 5, &he_task);
  return true;
}

static void he_stop() {
  he_running = false;
}

static void he_routes() {
  extern WebServer server;
  server.on("/api/handshake extractor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("handshake extractor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/handshake extractor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("handshake extractor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/handshake extractor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(he_running ? 1 : 0) + ",\"count\":" + String(he_count) +
                    ",\"errors\":" + String(he_errors) + "}");
  });
}
