#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// incident_manager: Incident management and tracking for detected threats
static bool im3_running = false;
static TaskHandle_t im3_task = nullptr;
static uint32_t im3_count = 0;
static uint32_t im3_errors = 0;

static void im3_run(void *) {
  im3_count = 0;
  im3_errors = 0;
  while (im3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    im3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  im3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool im3_start(const String &q) {
  if (im3_running)
    return false;
  im3_running = true;
  xTaskCreate(im3_run, "incident_manager", 4096, nullptr, 5, &im3_task);
  return true;
}

static void im3_stop() {
  im3_running = false;
}

static void im3_routes() {
  extern WebServer server;
  server.on("/api/incident manager/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("incident manager", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/incident manager/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("incident manager");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/incident manager/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(im3_running ? 1 : 0) + ",\"count\":" + String(im3_count) +
                    ",\"errors\":" + String(im3_errors) + "}");
  });
}
