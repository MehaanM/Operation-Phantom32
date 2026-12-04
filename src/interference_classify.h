#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// interference_classify: Classify interference sources: microwave, BT, Zigbee, etc.
static bool ic_running = false;
static TaskHandle_t ic_task = nullptr;
static uint32_t ic_count = 0;
static uint32_t ic_errors = 0;

static void ic_run(void *) {
  ic_count = 0;
  ic_errors = 0;
  while (ic_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ic_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ic_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ic_start(const String &q) {
  if (ic_running)
    return false;
  ic_running = true;
  xTaskCreate(ic_run, "interference_classify", 4096, nullptr, 5, &ic_task);
  return true;
}

static void ic_stop() {
  ic_running = false;
}

static void ic_routes() {
  extern WebServer server;
  server.on("/api/interference classify/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("interference classify", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/interference classify/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("interference classify");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/interference classify/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ic_running ? 1 : 0) + ",\"count\":" + String(ic_count) +
                    ",\"errors\":" + String(ic_errors) + "}");
  });
}
