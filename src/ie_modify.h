#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ie_modify: Modify specific IE fields in captured beacons
static bool im_running = false;
static TaskHandle_t im_task = nullptr;
static uint32_t im_count = 0;
static uint32_t im_errors = 0;

static void im_run(void *) {
  im_count = 0;
  im_errors = 0;
  while (im_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    im_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  im_task = nullptr;
  vTaskDelete(nullptr);
}

static bool im_start(const String &q) {
  if (im_running)
    return false;
  im_running = true;
  xTaskCreate(im_run, "ie_modify", 4096, nullptr, 5, &im_task);
  return true;
}

static void im_stop() {
  im_running = false;
}

static void im_routes() {
  extern WebServer server;
  server.on("/api/ie modify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ie modify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ie modify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ie modify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ie modify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(im_running ? 1 : 0) + ",\"count\":" + String(im_count) +
                    ",\"errors\":" + String(im_errors) + "}");
  });
}
