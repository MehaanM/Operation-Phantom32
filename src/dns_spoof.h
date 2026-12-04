#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dns_spoof: DNS spoofing for clients on the rogue AP network
static bool ds4_running = false;
static TaskHandle_t ds4_task = nullptr;
static uint32_t ds4_count = 0;
static uint32_t ds4_errors = 0;

static void ds4_run(void *) {
  ds4_count = 0;
  ds4_errors = 0;
  while (ds4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ds4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ds4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ds4_start(const String &q) {
  if (ds4_running)
    return false;
  ds4_running = true;
  xTaskCreate(ds4_run, "dns_spoof", 4096, nullptr, 5, &ds4_task);
  return true;
}

static void ds4_stop() {
  ds4_running = false;
}

static void ds4_routes() {
  extern WebServer server;
  server.on("/api/dns spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dns spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dns spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dns spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dns spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ds4_running ? 1 : 0) + ",\"count\":" + String(ds4_count) +
                    ",\"errors\":" + String(ds4_errors) + "}");
  });
}
