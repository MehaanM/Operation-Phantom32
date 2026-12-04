#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ccmp_inject: Inject CCMP-framed packets with replayed PN counters
static bool ci1_running = false;
static TaskHandle_t ci1_task = nullptr;
static uint32_t ci1_count = 0;
static uint32_t ci1_errors = 0;

static void ci1_run(void *) {
  ci1_count = 0;
  ci1_errors = 0;
  while (ci1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ci1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ci1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ci1_start(const String &q) {
  if (ci1_running)
    return false;
  ci1_running = true;
  xTaskCreate(ci1_run, "ccmp_inject", 4096, nullptr, 5, &ci1_task);
  return true;
}

static void ci1_stop() {
  ci1_running = false;
}

static void ci1_routes() {
  extern WebServer server;
  server.on("/api/ccmp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ccmp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ccmp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ccmp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ccmp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ci1_running ? 1 : 0) + ",\"count\":" + String(ci1_count) +
                    ",\"errors\":" + String(ci1_errors) + "}");
  });
}
