#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// interference_map: Map interference sources across all channels
static bool im4_running = false;
static TaskHandle_t im4_task = nullptr;
static uint32_t im4_count = 0;
static uint32_t im4_errors = 0;

static void im4_run(void *) {
  im4_count = 0;
  im4_errors = 0;
  while (im4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    im4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  im4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool im4_start(const String &q) {
  if (im4_running)
    return false;
  im4_running = true;
  xTaskCreate(im4_run, "interference_map", 4096, nullptr, 5, &im4_task);
  return true;
}

static void im4_stop() {
  im4_running = false;
}

static void im4_routes() {
  extern WebServer server;
  server.on("/api/interference map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("interference map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/interference map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("interference map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/interference map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(im4_running ? 1 : 0) + ",\"count\":" + String(im4_count) +
                    ",\"errors\":" + String(im4_errors) + "}");
  });
}
