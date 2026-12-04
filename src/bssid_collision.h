#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bssid_collision: Inject beacons with duplicate BSSIDs to cause AP table corruption
static bool m0639_running = false;
static TaskHandle_t m0639_task = nullptr;
static uint32_t m0639_count = 0;
static uint32_t m0639_errors = 0;

static void m0639_run(void *) {
  m0639_count = 0;
  m0639_errors = 0;
  while (m0639_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0639_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0639_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0639_start(const String &q) {
  if (m0639_running)
    return false;
  m0639_running = true;
  xTaskCreate(m0639_run, "bssid_collision", 4096, nullptr, 5, &m0639_task);
  return true;
}

static void m0639_stop() {
  m0639_running = false;
}

static void m0639_routes() {
  extern WebServer server;
  server.on("/api/bssid collision/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bssid collision", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bssid collision/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bssid collision");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bssid collision/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0639_running ? 1 : 0) + ",\"count\":" +
                    String(m0639_count) + ",\"errors\":" + String(m0639_errors) + "}");
  });
}
