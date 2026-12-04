#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// arp_poison: ARP cache poisoning for MITM on associated clients
static bool ap_running = false;
static TaskHandle_t ap_task = nullptr;
static uint32_t ap_count = 0;
static uint32_t ap_errors = 0;

static void ap_run(void *) {
  ap_count = 0;
  ap_errors = 0;
  while (ap_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ap_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ap_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ap_start(const String &q) {
  if (ap_running)
    return false;
  ap_running = true;
  xTaskCreate(ap_run, "arp_poison", 4096, nullptr, 5, &ap_task);
  return true;
}

static void ap_stop() {
  ap_running = false;
}

static void ap_routes() {
  extern WebServer server;
  server.on("/api/arp poison/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("arp poison", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/arp poison/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("arp poison");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/arp poison/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ap_running ? 1 : 0) + ",\"count\":" + String(ap_count) +
                    ",\"errors\":" + String(ap_errors) + "}");
  });
}
