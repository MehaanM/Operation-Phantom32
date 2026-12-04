#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// arp_fuzz: Fuzz ARP response handling in connected clients
static bool m0774_running = false;
static TaskHandle_t m0774_task = nullptr;
static uint32_t m0774_count = 0;
static uint32_t m0774_errors = 0;

static void m0774_run(void *) {
  m0774_count = 0;
  m0774_errors = 0;
  while (m0774_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0774_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0774_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0774_start(const String &q) {
  if (m0774_running)
    return false;
  m0774_running = true;
  xTaskCreate(m0774_run, "arp_fuzz", 4096, nullptr, 5, &m0774_task);
  return true;
}

static void m0774_stop() {
  m0774_running = false;
}

static void m0774_routes() {
  extern WebServer server;
  server.on("/api/arp fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("arp fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/arp fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("arp fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/arp fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0774_running ? 1 : 0) + ",\"count\":" +
                    String(m0774_count) + ",\"errors\":" + String(m0774_errors) + "}");
  });
}
