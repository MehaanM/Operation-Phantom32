#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_alert: Real-time alert when evil twin AP is detected nearby
static bool eta_running = false;
static TaskHandle_t eta_task = nullptr;
static uint32_t eta_count = 0;
static uint32_t eta_errors = 0;

static void eta_run(void *) {
  eta_count = 0;
  eta_errors = 0;
  while (eta_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    eta_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  eta_task = nullptr;
  vTaskDelete(nullptr);
}

static bool eta_start(const String &q) {
  if (eta_running)
    return false;
  eta_running = true;
  xTaskCreate(eta_run, "evil_twin_alert", 4096, nullptr, 5, &eta_task);
  return true;
}

static void eta_stop() {
  eta_running = false;
}

static void eta_routes() {
  extern WebServer server;
  server.on("/api/evil twin alert/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin alert", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin alert/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin alert");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin alert/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(eta_running ? 1 : 0) + ",\"count\":" + String(eta_count) +
                    ",\"errors\":" + String(eta_errors) + "}");
  });
}
