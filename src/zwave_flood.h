#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zwave_flood: Flood a Z-Wave network with explore frames
static bool m0864_running = false;
static TaskHandle_t m0864_task = nullptr;
static uint32_t m0864_count = 0;
static uint32_t m0864_errors = 0;

static void m0864_run(void *) {
  m0864_count = 0;
  m0864_errors = 0;
  while (m0864_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0864_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0864_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0864_start(const String &q) {
  if (m0864_running)
    return false;
  m0864_running = true;
  xTaskCreate(m0864_run, "zwave_flood", 4096, nullptr, 5, &m0864_task);
  return true;
}

static void m0864_stop() {
  m0864_running = false;
}

static void m0864_routes() {
  extern WebServer server;
  server.on("/api/zwave flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("zwave flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zwave flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("zwave flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zwave flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0864_running ? 1 : 0) + ",\"count\":" +
                    String(m0864_count) + ",\"errors\":" + String(m0864_errors) + "}");
  });
}
