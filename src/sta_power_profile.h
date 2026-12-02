#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_power_profile: Profile station power consumption from PS mode transitions
static bool m0676_running = false;
static TaskHandle_t m0676_task = nullptr;
static uint32_t m0676_count = 0;
static uint32_t m0676_errors = 0;

static void m0676_run(void *) {
  m0676_count = 0;
  m0676_errors = 0;
  while (m0676_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0676_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0676_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0676_start(const String &q) {
  if (m0676_running)
    return false;
  m0676_running = true;
  xTaskCreate(m0676_run, "sta_power_profile", 4096, nullptr, 5, &m0676_task);
  return true;
}

static void m0676_stop() {
  m0676_running = false;
}

static void m0676_routes() {
  extern WebServer server;
  server.on("/api/sta power profile/start", HTTP_POST, []() {
    bool ok = tool_start("sta power profile", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta power profile/stop", HTTP_POST, []() {
    tool_stop("sta power profile");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta power profile/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(m0676_running ? 1 : 0) + ",\"count\":" +
                    String(m0676_count) + ",\"errors\":" + String(m0676_errors) + "}");
  });
}
