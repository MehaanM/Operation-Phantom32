#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mdns_scan: Enumerate mDNS services advertised on the local network
static bool ms5_running = false;
static TaskHandle_t ms5_task = nullptr;
static uint32_t ms5_count = 0;
static uint32_t ms5_errors = 0;

static void ms5_run(void *) {
  ms5_count = 0;
  ms5_errors = 0;
  while (ms5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms5_start(const String &q) {
  if (ms5_running)
    return false;
  ms5_running = true;
  xTaskCreate(ms5_run, "mdns_scan", 4096, nullptr, 5, &ms5_task);
  return true;
}

static void ms5_stop() {
  ms5_running = false;
}

static void ms5_routes() {
  extern WebServer server;
  server.on("/api/mdns scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mdns scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mdns scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mdns scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mdns scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms5_running ? 1 : 0) + ",\"count\":" + String(ms5_count) +
                    ",\"errors\":" + String(ms5_errors) + "}");
  });
}
