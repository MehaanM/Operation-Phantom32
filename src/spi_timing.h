#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// spi_timing: Measure SPI transaction timing for device fingerprinting
static bool st_running = false;
static TaskHandle_t st_task = nullptr;
static uint32_t st_count = 0;
static uint32_t st_errors = 0;

static void st_run(void *) {
  st_count = 0;
  st_errors = 0;
  while (st_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    st_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  st_task = nullptr;
  vTaskDelete(nullptr);
}

static bool st_start(const String &q) {
  if (st_running)
    return false;
  st_running = true;
  xTaskCreate(st_run, "spi_timing", 4096, nullptr, 5, &st_task);
  return true;
}

static void st_stop() {
  st_running = false;
}

static void st_routes() {
  extern WebServer server;
  server.on("/api/spi timing/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("spi timing", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/spi timing/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("spi timing");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spi timing/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(st_running ? 1 : 0) + ",\"count\":" + String(st_count) +
                    ",\"errors\":" + String(st_errors) + "}");
  });
}
