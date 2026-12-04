#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// easymesh_inject: Inject EasyMesh topology/steering messages
static bool ei1_running = false;
static TaskHandle_t ei1_task = nullptr;
static uint32_t ei1_count = 0;
static uint32_t ei1_errors = 0;

static void ei1_run(void *) {
  ei1_count = 0;
  ei1_errors = 0;
  while (ei1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ei1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ei1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ei1_start(const String &q) {
  if (ei1_running)
    return false;
  ei1_running = true;
  xTaskCreate(ei1_run, "easymesh_inject", 4096, nullptr, 5, &ei1_task);
  return true;
}

static void ei1_stop() {
  ei1_running = false;
}

static void ei1_routes() {
  extern WebServer server;
  server.on("/api/easymesh inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("easymesh inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/easymesh inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("easymesh inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/easymesh inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ei1_running ? 1 : 0) + ",\"count\":" + String(ei1_count) +
                    ",\"errors\":" + String(ei1_errors) + "}");
  });
}
