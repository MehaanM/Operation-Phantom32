#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dns_fuzz: Fuzz DNS response handling in clients on the network
static bool m0775_running = false;
static TaskHandle_t m0775_task = nullptr;
static uint32_t m0775_count = 0;
static uint32_t m0775_errors = 0;

static void m0775_run(void *) {
  m0775_count = 0;
  m0775_errors = 0;
  while (m0775_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0775_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0775_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0775_start(const String &q) {
  if (m0775_running)
    return false;
  m0775_running = true;
  xTaskCreate(m0775_run, "dns_fuzz", 4096, nullptr, 5, &m0775_task);
  return true;
}

static void m0775_stop() {
  m0775_running = false;
}

static void m0775_routes() {
  extern WebServer server;
  server.on("/api/dns fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dns fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dns fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dns fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dns fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0775_running ? 1 : 0) + ",\"count\":" +
                    String(m0775_count) + ",\"errors\":" + String(m0775_errors) + "}");
  });
}
