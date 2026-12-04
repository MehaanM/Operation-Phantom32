#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mqtt_inject: Inject MQTT PUBLISH messages to target topics
static bool mi2_running = false;
static TaskHandle_t mi2_task = nullptr;
static uint32_t mi2_count = 0;
static uint32_t mi2_errors = 0;

static void mi2_run(void *) {
  mi2_count = 0;
  mi2_errors = 0;
  while (mi2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mi2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mi2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mi2_start(const String &q) {
  if (mi2_running)
    return false;
  mi2_running = true;
  xTaskCreate(mi2_run, "mqtt_inject", 4096, nullptr, 5, &mi2_task);
  return true;
}

static void mi2_stop() {
  mi2_running = false;
}

static void mi2_routes() {
  extern WebServer server;
  server.on("/api/mqtt inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mqtt inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mqtt inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mqtt inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mqtt inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mi2_running ? 1 : 0) + ",\"count\":" + String(mi2_count) +
                    ",\"errors\":" + String(mi2_errors) + "}");
  });
}
