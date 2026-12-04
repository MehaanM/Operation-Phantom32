#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// amqp_inject: Inject AMQP frames to target message queues
static bool ai_running = false;
static TaskHandle_t ai_task = nullptr;
static uint32_t ai_count = 0;
static uint32_t ai_errors = 0;

static void ai_run(void *) {
  ai_count = 0;
  ai_errors = 0;
  while (ai_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ai_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ai_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ai_start(const String &q) {
  if (ai_running)
    return false;
  ai_running = true;
  xTaskCreate(ai_run, "amqp_inject", 4096, nullptr, 5, &ai_task);
  return true;
}

static void ai_stop() {
  ai_running = false;
}

static void ai_routes() {
  extern WebServer server;
  server.on("/api/amqp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("amqp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/amqp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("amqp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/amqp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ai_running ? 1 : 0) + ",\"count\":" + String(ai_count) +
                    ",\"errors\":" + String(ai_errors) + "}");
  });
}
