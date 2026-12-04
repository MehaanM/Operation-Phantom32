#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mdns_inject: Inject mDNS announcements to poison service discovery
static bool mi5_running = false;
static TaskHandle_t mi5_task = nullptr;
static uint32_t mi5_count = 0;
static uint32_t mi5_errors = 0;

static void mi5_run(void *) {
  mi5_count = 0;
  mi5_errors = 0;
  while (mi5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi5_start(const String &q) {
  if (mi5_running)
    return false;
  mi5_running = true;
  xTaskCreate(mi5_run, "mdns_inject", 4096, nullptr, 5, &mi5_task);
  return true;
}

static void mi5_stop() {
  mi5_running = false;
}

static void mi5_routes() {
  extern WebServer server;
  server.on("/api/mdns inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mdns inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mdns inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mdns inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mdns inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi5_running ? 1 : 0) + ",\"count\":" + String(mi5_count) +
                    ",\"errors\":" + String(mi5_errors) + "}");
  });
}
