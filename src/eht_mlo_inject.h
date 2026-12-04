#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eht_mlo_inject: Inject 802.11be Multi-Link Operation frames
static bool emi_running = false;
static TaskHandle_t emi_task = nullptr;
static uint32_t emi_count = 0;
static uint32_t emi_errors = 0;

static void emi_run(void *) {
  emi_count = 0;
  emi_errors = 0;
  while (emi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    emi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  emi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool emi_start(const String &q) {
  if (emi_running)
    return false;
  emi_running = true;
  xTaskCreate(emi_run, "eht_mlo_inject", 4096, nullptr, 5, &emi_task);
  return true;
}

static void emi_stop() {
  emi_running = false;
}

static void emi_routes() {
  extern WebServer server;
  server.on("/api/eht mlo inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eht mlo inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eht mlo inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eht mlo inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eht mlo inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(emi_running ? 1 : 0) + ",\"count\":" + String(emi_count) +
                    ",\"errors\":" + String(emi_errors) + "}");
  });
}
