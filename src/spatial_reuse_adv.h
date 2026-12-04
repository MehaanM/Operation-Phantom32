#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spatial_reuse_adv: Advanced 802.11ax spatial reuse optimization analysis
static bool sra_running = false;
static TaskHandle_t sra_task = nullptr;
static uint32_t sra_count = 0;
static uint32_t sra_errors = 0;

static void sra_run(void *) {
  sra_count = 0;
  sra_errors = 0;
  while (sra_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sra_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sra_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sra_start(const String &q) {
  if (sra_running)
    return false;
  sra_running = true;
  xTaskCreate(sra_run, "spatial_reuse_adv", 4096, nullptr, 5, &sra_task);
  return true;
}

static void sra_stop() {
  sra_running = false;
}

static void sra_routes() {
  extern WebServer server;
  server.on("/api/spatial reuse adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spatial reuse adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spatial reuse adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spatial reuse adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spatial reuse adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sra_running ? 1 : 0) + ",\"count\":" + String(sra_count) +
                    ",\"errors\":" + String(sra_errors) + "}");
  });
}
