#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ssid_clone_attack: Clone exact SSID/BSSID/channel of an observed AP
static bool m0633_running = false;
static TaskHandle_t m0633_task = nullptr;
static uint32_t m0633_count = 0;
static uint32_t m0633_errors = 0;

static void m0633_run(void *) {
  m0633_count = 0;
  m0633_errors = 0;
  while (m0633_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0633_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0633_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0633_start(const String &q) {
  if (m0633_running)
    return false;
  m0633_running = true;
  xTaskCreate(m0633_run, "ssid_clone_attack", 4096, nullptr, 5, &m0633_task);
  return true;
}

static void m0633_stop() {
  m0633_running = false;
}

static void m0633_routes() {
  extern WebServer server;
  server.on("/api/ssid clone attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ssid clone attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ssid clone attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ssid clone attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ssid clone attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0633_running ? 1 : 0) + ",\"count\":" +
                    String(m0633_count) + ",\"errors\":" + String(m0633_errors) + "}");
  });
}
