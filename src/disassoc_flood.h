#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// disassoc_flood: High-rate disassociation frame flood against a target AP
static bool df_running = false;
static TaskHandle_t df_task = nullptr;
static uint32_t df_count = 0;
static uint32_t df_errors = 0;

static void df_run(void *) {
  df_count = 0;
  df_errors = 0;
  while (df_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    df_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  df_task = nullptr;
  vTaskDelete(nullptr);
}

static bool df_start(const String &q) {
  if (df_running)
    return false;
  df_running = true;
  xTaskCreate(df_run, "disassoc_flood", 4096, nullptr, 5, &df_task);
  return true;
}

static void df_stop() {
  df_running = false;
}

static void df_routes() {
  extern WebServer server;
  server.on("/api/disassoc flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("disassoc flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/disassoc flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("disassoc flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/disassoc flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(df_running ? 1 : 0) + ",\"count\":" + String(df_count) +
                    ",\"errors\":" + String(df_errors) + "}");
  });
}
