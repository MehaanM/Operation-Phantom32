#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_all_channels: Simultaneous deauth on all 2.4 and 5 GHz channels
static bool m0620_running = false;
static TaskHandle_t m0620_task = nullptr;
static uint32_t m0620_count = 0;
static uint32_t m0620_errors = 0;

static void m0620_run(void *) {
  m0620_count = 0;
  m0620_errors = 0;
  while (m0620_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0620_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0620_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0620_start(const String &q) {
  if (m0620_running)
    return false;
  m0620_running = true;
  xTaskCreate(m0620_run, "deauth_all_channels", 4096, nullptr, 5, &m0620_task);
  return true;
}

static void m0620_stop() {
  m0620_running = false;
}

static void m0620_routes() {
  extern WebServer server;
  server.on("/api/deauth all channels/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth all channels", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth all channels/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth all channels");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth all channels/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0620_running ? 1 : 0) + ",\"count\":" +
                    String(m0620_count) + ",\"errors\":" + String(m0620_errors) + "}");
  });
}
