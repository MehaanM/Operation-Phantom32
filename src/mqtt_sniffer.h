#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mqtt_sniffer: Passive MQTT traffic sniffer over WiFi
static bool ms1_running = false;
static TaskHandle_t ms1_task = nullptr;
static uint32_t ms1_count = 0;
static uint32_t ms1_errors = 0;

static void ms1_run(void *) {
  ms1_count = 0;
  ms1_errors = 0;
  while (ms1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ms1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ms1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ms1_start(const String &q) {
  if (ms1_running)
    return false;
  ms1_running = true;
  xTaskCreate(ms1_run, "mqtt_sniffer", 4096, nullptr, 5, &ms1_task);
  return true;
}

static void ms1_stop() {
  ms1_running = false;
}

static void ms1_routes() {
  extern WebServer server;
  server.on("/api/mqtt sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mqtt sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mqtt sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mqtt sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mqtt sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ms1_running ? 1 : 0) + ",\"count\":" + String(ms1_count) +
                    ",\"errors\":" + String(ms1_errors) + "}");
  });
}
