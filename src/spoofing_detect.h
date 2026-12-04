#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spoofing_detect: Detect MAC address spoofing on the monitored network
static bool sd_running = false;
static TaskHandle_t sd_task = nullptr;
static uint32_t sd_count = 0;
static uint32_t sd_errors = 0;

static void sd_run(void *) {
  sd_count = 0;
  sd_errors = 0;
  while (sd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sd_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sd_start(const String &q) {
  if (sd_running)
    return false;
  sd_running = true;
  xTaskCreate(sd_run, "spoofing_detect", 4096, nullptr, 5, &sd_task);
  return true;
}

static void sd_stop() {
  sd_running = false;
}

static void sd_routes() {
  extern WebServer server;
  server.on("/api/spoofing detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spoofing detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spoofing detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spoofing detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spoofing detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sd_running ? 1 : 0) + ",\"count\":" + String(sd_count) +
                    ",\"errors\":" + String(sd_errors) + "}");
  });
}
