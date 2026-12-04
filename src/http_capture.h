#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// http_capture: Capture HTTP requests from clients on the network
static bool hc_running = false;
static TaskHandle_t hc_task = nullptr;
static uint32_t hc_count = 0;
static uint32_t hc_errors = 0;

static void hc_run(void *) {
  hc_count = 0;
  hc_errors = 0;
  while (hc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hc_start(const String &q) {
  if (hc_running)
    return false;
  hc_running = true;
  xTaskCreate(hc_run, "http_capture", 4096, nullptr, 5, &hc_task);
  return true;
}

static void hc_stop() {
  hc_running = false;
}

static void hc_routes() {
  extern WebServer server;
  server.on("/api/http capture/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("http capture", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/http capture/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("http capture");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/http capture/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hc_running ? 1 : 0) + ",\"count\":" + String(hc_count) +
                    ",\"errors\":" + String(hc_errors) + "}");
  });
}
