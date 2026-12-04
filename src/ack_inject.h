#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ack_inject: Inject spurious ACK frames to confuse retransmission logic
static bool ai4_running = false;
static TaskHandle_t ai4_task = nullptr;
static uint32_t ai4_count = 0;
static uint32_t ai4_errors = 0;

static void ai4_run(void *) {
  ai4_count = 0;
  ai4_errors = 0;
  while (ai4_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ai4_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ai4_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ai4_start(const String &q) {
  if (ai4_running)
    return false;
  ai4_running = true;
  xTaskCreate(ai4_run, "ack_inject", 4096, nullptr, 5, &ai4_task);
  return true;
}

static void ai4_stop() {
  ai4_running = false;
}

static void ai4_routes() {
  extern WebServer server;
  server.on("/api/ack inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ack inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ack inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ack inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ack inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ai4_running ? 1 : 0) + ",\"count\":" + String(ai4_count) +
                    ",\"errors\":" + String(ai4_errors) + "}");
  });
}
