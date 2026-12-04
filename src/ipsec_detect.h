#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ipsec_detect: Detect IPsec IKE/ESP traffic patterns
static bool c3_007_running = false;
static TaskHandle_t c3_007_task = nullptr;
static uint32_t c3_007_count = 0;
static uint32_t c3_007_errors = 0;

static void c3_007_run(void *) {
  c3_007_count = 0;
  c3_007_errors = 0;
  while (c3_007_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_007_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_007_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_007_start(const String &q) {
  if (c3_007_running)
    return false;
  c3_007_running = true;
  xTaskCreate(c3_007_run, "ipsec_detect", 4096, nullptr, 5, &c3_007_task);
  return true;
}

static void c3_007_stop() {
  c3_007_running = false;
}

static void c3_007_routes() {
  extern WebServer server;
  server.on("/api/ipsec detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ipsec detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ipsec detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ipsec detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ipsec detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_007_running ? 1 : 0) + ",\"count\":" +
                    String(c3_007_count) + ",\"errors\":" + String(c3_007_errors) + "}");
  });
}
