#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sta_mac_randomization: Detect and correlate MAC-randomized client identities
static bool m0680_running = false;
static TaskHandle_t m0680_task = nullptr;
static uint32_t m0680_count = 0;
static uint32_t m0680_errors = 0;

static void m0680_run(void *) {
  m0680_count = 0;
  m0680_errors = 0;
  while (m0680_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0680_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0680_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0680_start(const String &q) {
  if (m0680_running)
    return false;
  m0680_running = true;
  xTaskCreate(m0680_run, "sta_mac_randomization", 4096, nullptr, 5, &m0680_task);
  return true;
}

static void m0680_stop() {
  m0680_running = false;
}

static void m0680_routes() {
  extern WebServer server;
  server.on("/api/sta mac randomization/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sta mac randomization", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sta mac randomization/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sta mac randomization");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sta mac randomization/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0680_running ? 1 : 0) + ",\"count\":" +
                    String(m0680_count) + ",\"errors\":" + String(m0680_errors) + "}");
  });
}
