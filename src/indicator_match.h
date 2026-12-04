#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// indicator_match: Match observed IOCs against configured indicator lists
static bool im2_running = false;
static TaskHandle_t im2_task = nullptr;
static uint32_t im2_count = 0;
static uint32_t im2_errors = 0;

static void im2_run(void *) {
  im2_count = 0;
  im2_errors = 0;
  while (im2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    im2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  im2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool im2_start(const String &q) {
  if (im2_running)
    return false;
  im2_running = true;
  xTaskCreate(im2_run, "indicator_match", 4096, nullptr, 5, &im2_task);
  return true;
}

static void im2_stop() {
  im2_running = false;
}

static void im2_routes() {
  extern WebServer server;
  server.on("/api/indicator match/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("indicator match", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/indicator match/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("indicator match");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/indicator match/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(im2_running ? 1 : 0) + ",\"count\":" + String(im2_count) +
                    ",\"errors\":" + String(im2_errors) + "}");
  });
}
