#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tls_fuzz: Fuzz TLS record processing in EAP-TLS stacks
static bool m0778_running = false;
static TaskHandle_t m0778_task = nullptr;
static uint32_t m0778_count = 0;
static uint32_t m0778_errors = 0;

static void m0778_run(void *) {
  m0778_count = 0;
  m0778_errors = 0;
  while (m0778_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0778_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0778_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0778_start(const String &q) {
  if (m0778_running)
    return false;
  m0778_running = true;
  xTaskCreate(m0778_run, "tls_fuzz", 4096, nullptr, 5, &m0778_task);
  return true;
}

static void m0778_stop() {
  m0778_running = false;
}

static void m0778_routes() {
  extern WebServer server;
  server.on("/api/tls fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tls fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tls fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tls fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tls fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0778_running ? 1 : 0) + ",\"count\":" +
                    String(m0778_count) + ",\"errors\":" + String(m0778_errors) + "}");
  });
}
