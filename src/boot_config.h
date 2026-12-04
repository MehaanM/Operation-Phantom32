#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// boot_config: Boot-time configuration manager
static bool m0952_running = false;
static TaskHandle_t m0952_task = nullptr;
static uint32_t m0952_count = 0;
static uint32_t m0952_errors = 0;

static void m0952_run(void *) {
  m0952_count = 0;
  m0952_errors = 0;
  while (m0952_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0952_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0952_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0952_start(const String &q) {
  if (m0952_running)
    return false;
  m0952_running = true;
  xTaskCreate(m0952_run, "boot_config", 4096, nullptr, 5, &m0952_task);
  return true;
}

static void m0952_stop() {
  m0952_running = false;
}

static void m0952_routes() {
  extern WebServer server;
  server.on("/api/boot config/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("boot config", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/boot config/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("boot config");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/boot config/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0952_running ? 1 : 0) + ",\"count\":" +
                    String(m0952_count) + ",\"errors\":" + String(m0952_errors) + "}");
  });
}
