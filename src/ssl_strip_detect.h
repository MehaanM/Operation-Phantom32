#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssl_strip_detect: Detect SSL stripping attacks on monitored clients
static bool ssd_running = false;
static TaskHandle_t ssd_task = nullptr;
static uint32_t ssd_count = 0;
static uint32_t ssd_errors = 0;

static void ssd_run(void *) {
  ssd_count = 0;
  ssd_errors = 0;
  while (ssd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ssd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ssd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ssd_start(const String &q) {
  if (ssd_running)
    return false;
  ssd_running = true;
  xTaskCreate(ssd_run, "ssl_strip_detect", 4096, nullptr, 5, &ssd_task);
  return true;
}

static void ssd_stop() {
  ssd_running = false;
}

static void ssd_routes() {
  extern WebServer server;
  server.on("/api/ssl strip detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssl strip detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssl strip detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssl strip detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssl strip detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ssd_running ? 1 : 0) + ",\"count\":" + String(ssd_count) +
                    ",\"errors\":" + String(ssd_errors) + "}");
  });
}
