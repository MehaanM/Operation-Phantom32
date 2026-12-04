#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// backhaul_scan: Scan and map EasyMesh backhaul links
static bool bs2_running = false;
static TaskHandle_t bs2_task = nullptr;
static uint32_t bs2_count = 0;
static uint32_t bs2_errors = 0;

static void bs2_run(void *) {
  bs2_count = 0;
  bs2_errors = 0;
  while (bs2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bs2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bs2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bs2_start(const String &q) {
  if (bs2_running)
    return false;
  bs2_running = true;
  xTaskCreate(bs2_run, "backhaul_scan", 4096, nullptr, 5, &bs2_task);
  return true;
}

static void bs2_stop() {
  bs2_running = false;
}

static void bs2_routes() {
  extern WebServer server;
  server.on("/api/backhaul scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("backhaul scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/backhaul scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("backhaul scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/backhaul scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bs2_running ? 1 : 0) + ",\"count\":" + String(bs2_count) +
                    ",\"errors\":" + String(bs2_errors) + "}");
  });
}
