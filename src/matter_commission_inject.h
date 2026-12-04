#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// matter_commission_inject: Inject crafted Matter commissioning frames
static bool m0828_running = false;
static TaskHandle_t m0828_task = nullptr;
static uint32_t m0828_count = 0;
static uint32_t m0828_errors = 0;

static void m0828_run(void *) {
  m0828_count = 0;
  m0828_errors = 0;
  while (m0828_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0828_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0828_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0828_start(const String &q) {
  if (m0828_running)
    return false;
  m0828_running = true;
  xTaskCreate(m0828_run, "matter_commission_inject", 4096, nullptr, 5, &m0828_task);
  return true;
}

static void m0828_stop() {
  m0828_running = false;
}

static void m0828_routes() {
  extern WebServer server;
  server.on("/api/matter commission inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("matter commission inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/matter commission inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("matter commission inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/matter commission inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0828_running ? 1 : 0) + ",\"count\":" +
                    String(m0828_count) + ",\"errors\":" + String(m0828_errors) + "}");
  });
}
