#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_tls: Evil twin with forged TLS certificate for HTTPS interception
static bool ett_running = false;
static TaskHandle_t ett_task = nullptr;
static uint32_t ett_count = 0;
static uint32_t ett_errors = 0;

static void ett_run(void *) {
  ett_count = 0;
  ett_errors = 0;
  while (ett_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ett_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ett_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ett_start(const String &q) {
  if (ett_running)
    return false;
  ett_running = true;
  xTaskCreate(ett_run, "evil_twin_tls", 4096, nullptr, 5, &ett_task);
  return true;
}

static void ett_stop() {
  ett_running = false;
}

static void ett_routes() {
  extern WebServer server;
  server.on("/api/evil twin tls/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin tls", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin tls/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin tls");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin tls/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ett_running ? 1 : 0) + ",\"count\":" + String(ett_count) +
                    ",\"errors\":" + String(ett_errors) + "}");
  });
}
