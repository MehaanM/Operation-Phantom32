#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// config_extractor: Extract and display all stored firmware configuration
static bool ce1_running = false;
static TaskHandle_t ce1_task = nullptr;
static uint32_t ce1_count = 0;
static uint32_t ce1_errors = 0;

static void ce1_run(void *) {
  ce1_count = 0;
  ce1_errors = 0;
  while (ce1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ce1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ce1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ce1_start(const String &q) {
  if (ce1_running)
    return false;
  ce1_running = true;
  xTaskCreate(ce1_run, "config_extractor", 4096, nullptr, 5, &ce1_task);
  return true;
}

static void ce1_stop() {
  ce1_running = false;
}

static void ce1_routes() {
  extern WebServer server;
  server.on("/api/config extractor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("config extractor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/config extractor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("config extractor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/config extractor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ce1_running ? 1 : 0) + ",\"count\":" + String(ce1_count) +
                    ",\"errors\":" + String(ce1_errors) + "}");
  });
}
