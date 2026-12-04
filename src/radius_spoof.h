#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// radius_spoof: Spoof RADIUS Access-Accept to bypass 802.1X authentication
static bool rs2_running = false;
static TaskHandle_t rs2_task = nullptr;
static uint32_t rs2_count = 0;
static uint32_t rs2_errors = 0;

static void rs2_run(void *) {
  rs2_count = 0;
  rs2_errors = 0;
  while (rs2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rs2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rs2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rs2_start(const String &q) {
  if (rs2_running)
    return false;
  rs2_running = true;
  xTaskCreate(rs2_run, "radius_spoof", 4096, nullptr, 5, &rs2_task);
  return true;
}

static void rs2_stop() {
  rs2_running = false;
}

static void rs2_routes() {
  extern WebServer server;
  server.on("/api/radius spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("radius spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/radius spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("radius spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/radius spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rs2_running ? 1 : 0) + ",\"count\":" + String(rs2_count) +
                    ",\"errors\":" + String(rs2_errors) + "}");
  });
}
