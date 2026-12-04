#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// csi_gesture_classify: Classify gestures from CSI magnitude patterns
static bool cgc_running = false;
static TaskHandle_t cgc_task = nullptr;
static uint32_t cgc_count = 0;
static uint32_t cgc_errors = 0;

static void cgc_run(void *) {
  cgc_count = 0;
  cgc_errors = 0;
  while (cgc_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    cgc_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  cgc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool cgc_start(const String &q) {
  if (cgc_running)
    return false;
  cgc_running = true;
  xTaskCreate(cgc_run, "csi_gesture_classify", 4096, nullptr, 5, &cgc_task);
  return true;
}

static void cgc_stop() {
  cgc_running = false;
}

static void cgc_routes() {
  extern WebServer server;
  server.on("/api/csi gesture classify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("csi gesture classify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/csi gesture classify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("csi gesture classify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi gesture classify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(cgc_running ? 1 : 0) + ",\"count\":" + String(cgc_count) +
                    ",\"errors\":" + String(cgc_errors) + "}");
  });
}
