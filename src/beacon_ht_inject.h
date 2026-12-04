#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// beacon_ht_inject: Inject beacons with crafted HT Capabilities IE
static bool m0610_running = false;
static TaskHandle_t m0610_task = nullptr;
static uint32_t m0610_count = 0;
static uint32_t m0610_errors = 0;

static void m0610_run(void *) {
  m0610_count = 0;
  m0610_errors = 0;
  while (m0610_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0610_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0610_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0610_start(const String &q) {
  if (m0610_running)
    return false;
  m0610_running = true;
  xTaskCreate(m0610_run, "beacon_ht_inject", 4096, nullptr, 5, &m0610_task);
  return true;
}

static void m0610_stop() {
  m0610_running = false;
}

static void m0610_routes() {
  extern WebServer server;
  server.on("/api/beacon ht inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("beacon ht inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/beacon ht inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("beacon ht inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/beacon ht inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0610_running ? 1 : 0) + ",\"count\":" +
                    String(m0610_count) + ",\"errors\":" + String(m0610_errors) + "}");
  });
}
