#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mdns_spoof: Spoof mDNS responses to redirect .local service lookups
static bool ms4_running = false;
static TaskHandle_t ms4_task = nullptr;
static uint32_t ms4_count = 0;
static uint32_t ms4_errors = 0;

static void ms4_run(void *) {
  ms4_count = 0;
  ms4_errors = 0;
  while (ms4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms4_start(const String &q) {
  if (ms4_running)
    return false;
  ms4_running = true;
  xTaskCreate(ms4_run, "mdns_spoof", 4096, nullptr, 5, &ms4_task);
  return true;
}

static void ms4_stop() {
  ms4_running = false;
}

static void ms4_routes() {
  extern WebServer server;
  server.on("/api/mdns spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mdns spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mdns spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mdns spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mdns spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms4_running ? 1 : 0) + ",\"count\":" + String(ms4_count) +
                    ",\"errors\":" + String(ms4_errors) + "}");
  });
}
