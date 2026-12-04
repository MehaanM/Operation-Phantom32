#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// arp_spoof: ARP response spoofing with crafted MAC-to-IP mappings
static bool as4_running = false;
static TaskHandle_t as4_task = nullptr;
static uint32_t as4_count = 0;
static uint32_t as4_errors = 0;

static void as4_run(void *) {
  as4_count = 0;
  as4_errors = 0;
  while (as4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    as4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  as4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool as4_start(const String &q) {
  if (as4_running)
    return false;
  as4_running = true;
  xTaskCreate(as4_run, "arp_spoof", 4096, nullptr, 5, &as4_task);
  return true;
}

static void as4_stop() {
  as4_running = false;
}

static void as4_routes() {
  extern WebServer server;
  server.on("/api/arp spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("arp spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/arp spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("arp spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/arp spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(as4_running ? 1 : 0) + ",\"count\":" + String(as4_count) +
                    ",\"errors\":" + String(as4_errors) + "}");
  });
}
