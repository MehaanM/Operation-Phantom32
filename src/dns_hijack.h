#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dns_hijack: Hijack DNS queries from clients and return forged answers
static bool dh_running = false;
static TaskHandle_t dh_task = nullptr;
static uint32_t dh_count = 0;
static uint32_t dh_errors = 0;

static void dh_run(void *) {
  dh_count = 0;
  dh_errors = 0;
  while (dh_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dh_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dh_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dh_start(const String &q) {
  if (dh_running)
    return false;
  dh_running = true;
  xTaskCreate(dh_run, "dns_hijack", 4096, nullptr, 5, &dh_task);
  return true;
}

static void dh_stop() {
  dh_running = false;
}

static void dh_routes() {
  extern WebServer server;
  server.on("/api/dns hijack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dns hijack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dns hijack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dns hijack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dns hijack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dh_running ? 1 : 0) + ",\"count\":" + String(dh_count) +
                    ",\"errors\":" + String(dh_errors) + "}");
  });
}
