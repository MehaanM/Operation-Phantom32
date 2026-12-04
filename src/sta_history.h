#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_history: Station association and roaming history
static bool sh_running = false;
static TaskHandle_t sh_task = nullptr;
static uint32_t sh_count = 0;
static uint32_t sh_errors = 0;

static void sh_run(void *) {
  sh_count = 0;
  sh_errors = 0;
  while (sh_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sh_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sh_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sh_start(const String &q) {
  if (sh_running)
    return false;
  sh_running = true;
  xTaskCreate(sh_run, "sta_history", 4096, nullptr, 5, &sh_task);
  return true;
}

static void sh_stop() {
  sh_running = false;
}

static void sh_routes() {
  extern WebServer server;
  server.on("/api/sta history/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta history", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta history/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta history");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta history/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sh_running ? 1 : 0) + ",\"count\":" + String(sh_count) +
                    ",\"errors\":" + String(sh_errors) + "}");
  });
}
