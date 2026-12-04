#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ie_malform: Inject malformed IEs to test AP parser robustness
static bool im1_running = false;
static TaskHandle_t im1_task = nullptr;
static uint32_t im1_count = 0;
static uint32_t im1_errors = 0;

static void im1_run(void *) {
  im1_count = 0;
  im1_errors = 0;
  while (im1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    im1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  im1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool im1_start(const String &q) {
  if (im1_running)
    return false;
  im1_running = true;
  xTaskCreate(im1_run, "ie_malform", 4096, nullptr, 5, &im1_task);
  return true;
}

static void im1_stop() {
  im1_running = false;
}

static void im1_routes() {
  extern WebServer server;
  server.on("/api/ie malform/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ie malform", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ie malform/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ie malform");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ie malform/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(im1_running ? 1 : 0) + ",\"count\":" + String(im1_count) +
                    ",\"errors\":" + String(im1_errors) + "}");
  });
}
