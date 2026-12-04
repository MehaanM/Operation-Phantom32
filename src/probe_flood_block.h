#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// probe_flood_block: Rate-limit probe flood attacks targeting monitored APs
static bool pfb_running = false;
static TaskHandle_t pfb_task = nullptr;
static uint32_t pfb_count = 0;
static uint32_t pfb_errors = 0;

static void pfb_run(void *) {
  pfb_count = 0;
  pfb_errors = 0;
  while (pfb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pfb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pfb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pfb_start(const String &q) {
  if (pfb_running)
    return false;
  pfb_running = true;
  xTaskCreate(pfb_run, "probe_flood_block", 4096, nullptr, 5, &pfb_task);
  return true;
}

static void pfb_stop() {
  pfb_running = false;
}

static void pfb_routes() {
  extern WebServer server;
  server.on("/api/probe flood block/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("probe flood block", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/probe flood block/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("probe flood block");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/probe flood block/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pfb_running ? 1 : 0) + ",\"count\":" + String(pfb_count) +
                    ",\"errors\":" + String(pfb_errors) + "}");
  });
}
