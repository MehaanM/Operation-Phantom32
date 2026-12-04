#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_mutate: Mutate captured frames by flipping random bits
static bool fm_running = false;
static TaskHandle_t fm_task = nullptr;
static uint32_t fm_count = 0;
static uint32_t fm_errors = 0;

static void fm_run(void *) {
  fm_count = 0;
  fm_errors = 0;
  while (fm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fm_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fm_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fm_start(const String &q) {
  if (fm_running)
    return false;
  fm_running = true;
  xTaskCreate(fm_run, "frame_mutate", 4096, nullptr, 5, &fm_task);
  return true;
}

static void fm_stop() {
  fm_running = false;
}

static void fm_routes() {
  extern WebServer server;
  server.on("/api/frame mutate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame mutate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame mutate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame mutate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame mutate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fm_running ? 1 : 0) + ",\"count\":" + String(fm_count) +
                    ",\"errors\":" + String(fm_errors) + "}");
  });
}
