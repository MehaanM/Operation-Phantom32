#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// erp_inject: Inject ERP IE to force 802.11b protection mode
static bool ei2_running = false;
static TaskHandle_t ei2_task = nullptr;
static uint32_t ei2_count = 0;
static uint32_t ei2_errors = 0;

static void ei2_run(void *) {
  ei2_count = 0;
  ei2_errors = 0;
  while (ei2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ei2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ei2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ei2_start(const String &q) {
  if (ei2_running)
    return false;
  ei2_running = true;
  xTaskCreate(ei2_run, "erp_inject", 4096, nullptr, 5, &ei2_task);
  return true;
}

static void ei2_stop() {
  ei2_running = false;
}

static void ei2_routes() {
  extern WebServer server;
  server.on("/api/erp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("erp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/erp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("erp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/erp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ei2_running ? 1 : 0) + ",\"count\":" + String(ei2_count) +
                    ",\"errors\":" + String(ei2_errors) + "}");
  });
}
