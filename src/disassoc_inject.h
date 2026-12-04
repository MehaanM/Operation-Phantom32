#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// disassoc_inject: Inject targeted disassociation frames to specific clients
static bool di_running = false;
static TaskHandle_t di_task = nullptr;
static uint32_t di_count = 0;
static uint32_t di_errors = 0;

static void di_run(void *) {
  di_count = 0;
  di_errors = 0;
  while (di_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di_start(const String &q) {
  if (di_running)
    return false;
  di_running = true;
  xTaskCreate(di_run, "disassoc_inject", 4096, nullptr, 5, &di_task);
  return true;
}

static void di_stop() {
  di_running = false;
}

static void di_routes() {
  extern WebServer server;
  server.on("/api/disassoc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("disassoc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/disassoc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("disassoc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/disassoc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di_running ? 1 : 0) + ",\"count\":" + String(di_count) +
                    ",\"errors\":" + String(di_errors) + "}");
  });
}
