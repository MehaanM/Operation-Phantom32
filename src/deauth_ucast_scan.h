#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_ucast_scan: Discover clients then send unicast deauth to each
static bool m0624_running = false;
static TaskHandle_t m0624_task = nullptr;
static uint32_t m0624_count = 0;
static uint32_t m0624_errors = 0;

static void m0624_run(void *) {
  m0624_count = 0;
  m0624_errors = 0;
  while (m0624_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0624_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0624_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0624_start(const String &q) {
  if (m0624_running)
    return false;
  m0624_running = true;
  xTaskCreate(m0624_run, "deauth_ucast_scan", 4096, nullptr, 5, &m0624_task);
  return true;
}

static void m0624_stop() {
  m0624_running = false;
}

static void m0624_routes() {
  extern WebServer server;
  server.on("/api/deauth ucast scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth ucast scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth ucast scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth ucast scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth ucast scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0624_running ? 1 : 0) + ",\"count\":" +
                    String(m0624_count) + ",\"errors\":" + String(m0624_errors) + "}");
  });
}
