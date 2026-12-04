#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// timeline_builder: Build a network event timeline from captured frames
static bool tb_running = false;
static TaskHandle_t tb_task = nullptr;
static uint32_t tb_count = 0;
static uint32_t tb_errors = 0;

static void tb_run(void *) {
  tb_count = 0;
  tb_errors = 0;
  while (tb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    tb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  tb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool tb_start(const String &q) {
  if (tb_running)
    return false;
  tb_running = true;
  xTaskCreate(tb_run, "timeline_builder", 4096, nullptr, 5, &tb_task);
  return true;
}

static void tb_stop() {
  tb_running = false;
}

static void tb_routes() {
  extern WebServer server;
  server.on("/api/timeline builder/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("timeline builder", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/timeline builder/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("timeline builder");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/timeline builder/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(tb_running ? 1 : 0) + ",\"count\":" + String(tb_count) +
                    ",\"errors\":" + String(tb_errors) + "}");
  });
}
