#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// krack_attack: KRACK 4-way handshake key reinstallation attack
static bool ka_running = false;
static TaskHandle_t ka_task = nullptr;
static uint32_t ka_count = 0;
static uint32_t ka_errors = 0;

static void ka_run(void *) {
  ka_count = 0;
  ka_errors = 0;
  while (ka_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ka_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ka_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ka_start(const String &q) {
  if (ka_running)
    return false;
  ka_running = true;
  xTaskCreate(ka_run, "krack_attack", 4096, nullptr, 5, &ka_task);
  return true;
}

static void ka_stop() {
  ka_running = false;
}

static void ka_routes() {
  extern WebServer server;
  server.on("/api/krack attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("krack attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/krack attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("krack attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/krack attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ka_running ? 1 : 0) + ",\"count\":" + String(ka_count) +
                    ",\"errors\":" + String(ka_errors) + "}");
  });
}
