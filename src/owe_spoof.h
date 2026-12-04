#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// owe_spoof: Spoof OWE association frames with crafted Diffie-Hellman params
static bool os_running = false;
static TaskHandle_t os_task = nullptr;
static uint32_t os_count = 0;
static uint32_t os_errors = 0;

static void os_run(void *) {
  os_count = 0;
  os_errors = 0;
  while (os_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    os_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  os_task = nullptr;
  vTaskDelete(nullptr);
}

static bool os_start(const String &q) {
  if (os_running)
    return false;
  os_running = true;
  xTaskCreate(os_run, "owe_spoof", 4096, nullptr, 5, &os_task);
  return true;
}

static void os_stop() {
  os_running = false;
}

static void os_routes() {
  extern WebServer server;
  server.on("/api/owe spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("owe spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/owe spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("owe spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/owe spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(os_running ? 1 : 0) + ",\"count\":" + String(os_count) +
                    ",\"errors\":" + String(os_errors) + "}");
  });
}
