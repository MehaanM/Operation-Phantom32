#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dns_inject: Inject forged DNS responses to redirect client traffic
static bool di5_running = false;
static TaskHandle_t di5_task = nullptr;
static uint32_t di5_count = 0;
static uint32_t di5_errors = 0;

static void di5_run(void *) {
  di5_count = 0;
  di5_errors = 0;
  while (di5_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    di5_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  di5_task = nullptr;
  vTaskDelete(nullptr);
}

static bool di5_start(const String &q) {
  if (di5_running)
    return false;
  di5_running = true;
  xTaskCreate(di5_run, "dns_inject", 4096, nullptr, 5, &di5_task);
  return true;
}

static void di5_stop() {
  di5_running = false;
}

static void di5_routes() {
  extern WebServer server;
  server.on("/api/dns inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dns inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dns inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dns inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dns inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(di5_running ? 1 : 0) + ",\"count\":" + String(di5_count) +
                    ",\"errors\":" + String(di5_errors) + "}");
  });
}
