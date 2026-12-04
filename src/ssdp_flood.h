#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssdp_flood: Flood network with UPnP/SSDP M-SEARCH requests
static bool c3_028_running = false;
static TaskHandle_t c3_028_task = nullptr;
static uint32_t c3_028_count = 0;
static uint32_t c3_028_errors = 0;

static void c3_028_run(void *) {
  c3_028_count = 0;
  c3_028_errors = 0;
  while (c3_028_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_028_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_028_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_028_start(const String &q) {
  if (c3_028_running)
    return false;
  c3_028_running = true;
  xTaskCreate(c3_028_run, "ssdp_flood", 4096, nullptr, 5, &c3_028_task);
  return true;
}

static void c3_028_stop() {
  c3_028_running = false;
}

static void c3_028_routes() {
  extern WebServer server;
  server.on("/api/ssdp flood/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssdp flood", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssdp flood/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssdp flood");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssdp flood/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_028_running ? 1 : 0) + ",\"count\":" +
                    String(c3_028_count) + ",\"errors\":" + String(c3_028_errors) + "}");
  });
}
