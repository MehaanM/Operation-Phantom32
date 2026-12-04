#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// erp_protect_inject: Inject ERP protection mode changes
static bool epi_running = false;
static TaskHandle_t epi_task = nullptr;
static uint32_t epi_count = 0;
static uint32_t epi_errors = 0;

static void epi_run(void *) {
  epi_count = 0;
  epi_errors = 0;
  while (epi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    epi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  epi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool epi_start(const String &q) {
  if (epi_running)
    return false;
  epi_running = true;
  xTaskCreate(epi_run, "erp_protect_inject", 4096, nullptr, 5, &epi_task);
  return true;
}

static void epi_stop() {
  epi_running = false;
}

static void epi_routes() {
  extern WebServer server;
  server.on("/api/erp protect inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("erp protect inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/erp protect inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("erp protect inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/erp protect inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(epi_running ? 1 : 0) + ",\"count\":" + String(epi_count) +
                    ",\"errors\":" + String(epi_errors) + "}");
  });
}
