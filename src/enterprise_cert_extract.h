#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// enterprise_cert_extract: Extract EAP-TLS certificates from enterprise auth sessions
static bool ece_running = false;
static TaskHandle_t ece_task = nullptr;
static uint32_t ece_count = 0;
static uint32_t ece_errors = 0;

static void ece_run(void *) {
  ece_count = 0;
  ece_errors = 0;
  while (ece_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ece_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ece_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ece_start(const String &q) {
  if (ece_running)
    return false;
  ece_running = true;
  xTaskCreate(ece_run, "enterprise_cert_extract", 4096, nullptr, 5, &ece_task);
  return true;
}

static void ece_stop() {
  ece_running = false;
}

static void ece_routes() {
  extern WebServer server;
  server.on("/api/enterprise cert extract/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("enterprise cert extract", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/enterprise cert extract/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("enterprise cert extract");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/enterprise cert extract/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ece_running ? 1 : 0) + ",\"count\":" + String(ece_count) +
                    ",\"errors\":" + String(ece_errors) + "}");
  });
}
