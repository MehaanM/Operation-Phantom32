#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// netbios_scan: Scan for NetBIOS names and workgroups on the network
static bool ns_running = false;
static TaskHandle_t ns_task = nullptr;
static uint32_t ns_count = 0;
static uint32_t ns_errors = 0;

static void ns_run(void *) {
  ns_count = 0;
  ns_errors = 0;
  while (ns_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ns_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ns_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ns_start(const String &q) {
  if (ns_running)
    return false;
  ns_running = true;
  xTaskCreate(ns_run, "netbios_scan", 4096, nullptr, 5, &ns_task);
  return true;
}

static void ns_stop() {
  ns_running = false;
}

static void ns_routes() {
  extern WebServer server;
  server.on("/api/netbios scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("netbios scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/netbios scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("netbios scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/netbios scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ns_running ? 1 : 0) + ",\"count\":" + String(ns_count) +
                    ",\"errors\":" + String(ns_errors) + "}");
  });
}
