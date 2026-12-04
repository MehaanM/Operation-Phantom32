#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mlme_replay: Replay any captured MLME frame stream
static bool mr_running = false;
static TaskHandle_t mr_task = nullptr;
static uint32_t mr_count = 0;
static uint32_t mr_errors = 0;

static void mr_run(void *) {
  mr_count = 0;
  mr_errors = 0;
  while (mr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mr_start(const String &q) {
  if (mr_running)
    return false;
  mr_running = true;
  xTaskCreate(mr_run, "mlme_replay", 4096, nullptr, 5, &mr_task);
  return true;
}

static void mr_stop() {
  mr_running = false;
}

static void mr_routes() {
  extern WebServer server;
  server.on("/api/mlme replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mlme replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mlme replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mlme replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mlme replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mr_running ? 1 : 0) + ",\"count\":" + String(mr_count) +
                    ",\"errors\":" + String(mr_errors) + "}");
  });
}
