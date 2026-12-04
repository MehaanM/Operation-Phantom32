#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// adjacent_channel_inject: Inject on an adjacent channel to cause interference
static bool aci_running = false;
static TaskHandle_t aci_task = nullptr;
static uint32_t aci_count = 0;
static uint32_t aci_errors = 0;

static void aci_run(void *) {
  aci_count = 0;
  aci_errors = 0;
  while (aci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    aci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  aci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool aci_start(const String &q) {
  if (aci_running)
    return false;
  aci_running = true;
  xTaskCreate(aci_run, "adjacent_channel_inject", 4096, nullptr, 5, &aci_task);
  return true;
}

static void aci_stop() {
  aci_running = false;
}

static void aci_routes() {
  extern WebServer server;
  server.on("/api/adjacent channel inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("adjacent channel inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/adjacent channel inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("adjacent channel inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/adjacent channel inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(aci_running ? 1 : 0) + ",\"count\":" + String(aci_count) +
                    ",\"errors\":" + String(aci_errors) + "}");
  });
}
