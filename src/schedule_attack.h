#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// schedule_attack: Schedule attacks to run at specified times
static bool sa_running = false;
static TaskHandle_t sa_task = nullptr;
static uint32_t sa_count = 0;
static uint32_t sa_errors = 0;

static void sa_run(void *) {
  sa_count = 0;
  sa_errors = 0;
  while (sa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sa_start(const String &q) {
  if (sa_running)
    return false;
  sa_running = true;
  xTaskCreate(sa_run, "schedule_attack", 4096, nullptr, 5, &sa_task);
  return true;
}

static void sa_stop() {
  sa_running = false;
}

static void sa_routes() {
  extern WebServer server;
  server.on("/api/schedule attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("schedule attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/schedule attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("schedule attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/schedule attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sa_running ? 1 : 0) + ",\"count\":" + String(sa_count) +
                    ",\"errors\":" + String(sa_errors) + "}");
  });
}
