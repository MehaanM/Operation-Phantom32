#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// nvs_reader: Read ESP32 NVS flash partition for stored configurations
static bool nr1_running = false;
static TaskHandle_t nr1_task = nullptr;
static uint32_t nr1_count = 0;
static uint32_t nr1_errors = 0;

static void nr1_run(void *) {
  nr1_count = 0;
  nr1_errors = 0;
  while (nr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    nr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  nr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool nr1_start(const String &q) {
  if (nr1_running)
    return false;
  nr1_running = true;
  xTaskCreate(nr1_run, "nvs_reader", 4096, nullptr, 5, &nr1_task);
  return true;
}

static void nr1_stop() {
  nr1_running = false;
}

static void nr1_routes() {
  extern WebServer server;
  server.on("/api/nvs reader/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("nvs reader", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/nvs reader/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("nvs reader");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nvs reader/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(nr1_running ? 1 : 0) + ",\"count\":" + String(nr1_count) +
                    ",\"errors\":" + String(nr1_errors) + "}");
  });
}
