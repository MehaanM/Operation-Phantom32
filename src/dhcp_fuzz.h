#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dhcp_fuzz: Fuzz DHCP message handling in AP/router
static bool m0773_running = false;
static TaskHandle_t m0773_task = nullptr;
static uint32_t m0773_count = 0;
static uint32_t m0773_errors = 0;

static void m0773_run(void *) {
  m0773_count = 0;
  m0773_errors = 0;
  while (m0773_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0773_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0773_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0773_start(const String &q) {
  if (m0773_running)
    return false;
  m0773_running = true;
  xTaskCreate(m0773_run, "dhcp_fuzz", 4096, nullptr, 5, &m0773_task);
  return true;
}

static void m0773_stop() {
  m0773_running = false;
}

static void m0773_routes() {
  extern WebServer server;
  server.on("/api/dhcp fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dhcp fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dhcp fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dhcp fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dhcp fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0773_running ? 1 : 0) + ",\"count\":" +
                    String(m0773_count) + ",\"errors\":" + String(m0773_errors) + "}");
  });
}
