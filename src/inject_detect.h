#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// inject_detect: Detect rogue frame injection on the monitored channel
static bool id_running = false;
static TaskHandle_t id_task = nullptr;
static uint32_t id_count = 0;
static uint32_t id_errors = 0;

static void id_run(void *) {
  id_count = 0;
  id_errors = 0;
  while (id_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    id_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  id_task = nullptr;
  vTaskDelete(nullptr);
}

static bool id_start(const String &q) {
  if (id_running)
    return false;
  id_running = true;
  xTaskCreate(id_run, "inject_detect", 4096, nullptr, 5, &id_task);
  return true;
}

static void id_stop() {
  id_running = false;
}

static void id_routes() {
  extern WebServer server;
  server.on("/api/inject detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("inject detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/inject detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("inject detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/inject detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(id_running ? 1 : 0) + ",\"count\":" + String(id_count) +
                    ",\"errors\":" + String(id_errors) + "}");
  });
}
