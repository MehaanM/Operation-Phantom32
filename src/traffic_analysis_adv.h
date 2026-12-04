#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// traffic_analysis_adv: Advanced traffic analysis for covert channel detection
static bool taa_running = false;
static TaskHandle_t taa_task = nullptr;
static uint32_t taa_count = 0;
static uint32_t taa_errors = 0;

static void taa_run(void *) {
  taa_count = 0;
  taa_errors = 0;
  while (taa_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    taa_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  taa_task = nullptr;
  vTaskDelete(nullptr);
}

static bool taa_start(const String &q) {
  if (taa_running)
    return false;
  taa_running = true;
  xTaskCreate(taa_run, "traffic_analysis_adv", 4096, nullptr, 5, &taa_task);
  return true;
}

static void taa_stop() {
  taa_running = false;
}

static void taa_routes() {
  extern WebServer server;
  server.on("/api/traffic analysis adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("traffic analysis adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/traffic analysis adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("traffic analysis adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/traffic analysis adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(taa_running ? 1 : 0) + ",\"count\":" + String(taa_count) +
                    ",\"errors\":" + String(taa_errors) + "}");
  });
}
