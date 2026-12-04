#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mqtt_topic_scan: Enumerate MQTT topics by subscribing with wildcard patterns
static bool mts_running = false;
static TaskHandle_t mts_task = nullptr;
static uint32_t mts_count = 0;
static uint32_t mts_errors = 0;

static void mts_run(void *) {
  mts_count = 0;
  mts_errors = 0;
  while (mts_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mts_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mts_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mts_start(const String &q) {
  if (mts_running)
    return false;
  mts_running = true;
  xTaskCreate(mts_run, "mqtt_topic_scan", 4096, nullptr, 5, &mts_task);
  return true;
}

static void mts_stop() {
  mts_running = false;
}

static void mts_routes() {
  extern WebServer server;
  server.on("/api/mqtt topic scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mqtt topic scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mqtt topic scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mqtt topic scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mqtt topic scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mts_running ? 1 : 0) + ",\"count\":" + String(mts_count) +
                    ",\"errors\":" + String(mts_errors) + "}");
  });
}
