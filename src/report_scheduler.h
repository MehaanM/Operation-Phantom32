#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// report_scheduler: Schedule automated network security reports
static bool rs1_running = false;
static TaskHandle_t rs1_task = nullptr;
static uint32_t rs1_count = 0;
static uint32_t rs1_errors = 0;

static void rs1_run(void *) {
  rs1_count = 0;
  rs1_errors = 0;
  while (rs1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rs1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rs1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rs1_start(const String &q) {
  if (rs1_running)
    return false;
  rs1_running = true;
  xTaskCreate(rs1_run, "report_scheduler", 4096, nullptr, 5, &rs1_task);
  return true;
}

static void rs1_stop() {
  rs1_running = false;
}

static void rs1_routes() {
  extern WebServer server;
  server.on("/api/report scheduler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("report scheduler", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/report scheduler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("report scheduler");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/report scheduler/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rs1_running ? 1 : 0) + ",\"count\":" + String(rs1_count) +
                    ",\"errors\":" + String(rs1_errors) + "}");
  });
}
