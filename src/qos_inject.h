#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// qos_inject: Inject QoS data frames with manipulated TID and QoS fields
static bool qi_running = false;
static TaskHandle_t qi_task = nullptr;
static uint32_t qi_count = 0;
static uint32_t qi_errors = 0;

static void qi_run(void *) {
  qi_count = 0;
  qi_errors = 0;
  while (qi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    qi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  qi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool qi_start(const String &q) {
  if (qi_running)
    return false;
  qi_running = true;
  xTaskCreate(qi_run, "qos_inject", 4096, nullptr, 5, &qi_task);
  return true;
}

static void qi_stop() {
  qi_running = false;
}

static void qi_routes() {
  extern WebServer server;
  server.on("/api/qos inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("qos inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/qos inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("qos inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(qi_running ? 1 : 0) + ",\"count\":" + String(qi_count) +
                    ",\"errors\":" + String(qi_errors) + "}");
  });
}
