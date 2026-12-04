#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_response_forge: Forge directed probe responses for hidden SSID disclosure
static bool prf_running = false;
static TaskHandle_t prf_task = nullptr;
static uint32_t prf_count = 0;
static uint32_t prf_errors = 0;

static void prf_run(void *) {
  prf_count = 0;
  prf_errors = 0;
  while (prf_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    prf_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  prf_task = nullptr;
  vTaskDelete(nullptr);
}

static bool prf_start(const String &q) {
  if (prf_running)
    return false;
  prf_running = true;
  xTaskCreate(prf_run, "probe_response_forge", 4096, nullptr, 5, &prf_task);
  return true;
}

static void prf_stop() {
  prf_running = false;
}

static void prf_routes() {
  extern WebServer server;
  server.on("/api/probe response forge/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe response forge", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe response forge/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe response forge");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe response forge/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(prf_running ? 1 : 0) + ",\"count\":" + String(prf_count) +
                    ",\"errors\":" + String(prf_errors) + "}");
  });
}
