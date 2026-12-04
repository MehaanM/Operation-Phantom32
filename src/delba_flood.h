#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// delba_flood: Flood a target with DELBA frames to degrade throughput
static bool df1_running = false;
static TaskHandle_t df1_task = nullptr;
static uint32_t df1_count = 0;
static uint32_t df1_errors = 0;

static void df1_run(void *) {
  df1_count = 0;
  df1_errors = 0;
  while (df1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    df1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  df1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool df1_start(const String &q) {
  if (df1_running)
    return false;
  df1_running = true;
  xTaskCreate(df1_run, "delba_flood", 4096, nullptr, 5, &df1_task);
  return true;
}

static void df1_stop() {
  df1_running = false;
}

static void df1_routes() {
  extern WebServer server;
  server.on("/api/delba flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("delba flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/delba flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("delba flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/delba flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(df1_running ? 1 : 0) + ",\"count\":" + String(df1_count) +
                    ",\"errors\":" + String(df1_errors) + "}");
  });
}
