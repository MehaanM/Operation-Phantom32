#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gps_logger: Log GPS coordinates alongside all network captures
static bool gl_running = false;
static TaskHandle_t gl_task = nullptr;
static uint32_t gl_count = 0;
static uint32_t gl_errors = 0;

static void gl_run(void *) {
  gl_count = 0;
  gl_errors = 0;
  while (gl_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gl_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gl_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gl_start(const String &q) {
  if (gl_running)
    return false;
  gl_running = true;
  xTaskCreate(gl_run, "gps_logger", 4096, nullptr, 5, &gl_task);
  return true;
}

static void gl_stop() {
  gl_running = false;
}

static void gl_routes() {
  extern WebServer server;
  server.on("/api/gps logger/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gps logger", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gps logger/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gps logger");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gps logger/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gl_running ? 1 : 0) + ",\"count\":" + String(gl_count) +
                    ",\"errors\":" + String(gl_errors) + "}");
  });
}
