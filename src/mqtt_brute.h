#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mqtt_brute: Brute-force MQTT broker credentials
static bool mb_running = false;
static TaskHandle_t mb_task = nullptr;
static uint32_t mb_count = 0;
static uint32_t mb_errors = 0;

static void mb_run(void *) {
  mb_count = 0;
  mb_errors = 0;
  while (mb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    mb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  mb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool mb_start(const String &q) {
  if (mb_running)
    return false;
  mb_running = true;
  xTaskCreate(mb_run, "mqtt_brute", 4096, nullptr, 5, &mb_task);
  return true;
}

static void mb_stop() {
  mb_running = false;
}

static void mb_routes() {
  extern WebServer server;
  server.on("/api/mqtt brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mqtt brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mqtt brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mqtt brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mqtt brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(mb_running ? 1 : 0) + ",\"count\":" + String(mb_count) +
                    ",\"errors\":" + String(mb_errors) + "}");
  });
}
