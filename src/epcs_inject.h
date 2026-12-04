#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// epcs_inject: Inject Emergency Preparedness Communication frames
static bool ei_running = false;
static TaskHandle_t ei_task = nullptr;
static uint32_t ei_count = 0;
static uint32_t ei_errors = 0;

static void ei_run(void *) {
  ei_count = 0;
  ei_errors = 0;
  while (ei_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ei_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ei_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ei_start(const String &q) {
  if (ei_running)
    return false;
  ei_running = true;
  xTaskCreate(ei_run, "epcs_inject", 4096, nullptr, 5, &ei_task);
  return true;
}

static void ei_stop() {
  ei_running = false;
}

static void ei_routes() {
  extern WebServer server;
  server.on("/api/epcs inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("epcs inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/epcs inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("epcs inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/epcs inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ei_running ? 1 : 0) + ",\"count\":" + String(ei_count) +
                    ",\"errors\":" + String(ei_errors) + "}");
  });
}
