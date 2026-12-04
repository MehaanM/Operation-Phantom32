#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wfd_inject: Inject Wi-Fi Display RTSP/IGMP frames
static bool wi1_running = false;
static TaskHandle_t wi1_task = nullptr;
static uint32_t wi1_count = 0;
static uint32_t wi1_errors = 0;

static void wi1_run(void *) {
  wi1_count = 0;
  wi1_errors = 0;
  while (wi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wi1_start(const String &q) {
  if (wi1_running)
    return false;
  wi1_running = true;
  xTaskCreate(wi1_run, "wfd_inject", 4096, nullptr, 5, &wi1_task);
  return true;
}

static void wi1_stop() {
  wi1_running = false;
}

static void wi1_routes() {
  extern WebServer server;
  server.on("/api/wfd inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wfd inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wfd inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wfd inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wfd inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wi1_running ? 1 : 0) + ",\"count\":" + String(wi1_count) +
                    ",\"errors\":" + String(wi1_errors) + "}");
  });
}
