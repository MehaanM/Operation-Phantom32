#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_neighbour_list: Build neighbour AP list from 802.11k reports
static bool m0698_running = false;
static TaskHandle_t m0698_task = nullptr;
static uint32_t m0698_count = 0;
static uint32_t m0698_errors = 0;

static void m0698_run(void *) {
  m0698_count = 0;
  m0698_errors = 0;
  while (m0698_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0698_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0698_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0698_start(const String &q) {
  if (m0698_running)
    return false;
  m0698_running = true;
  xTaskCreate(m0698_run, "ap_neighbour_list", 4096, nullptr, 5, &m0698_task);
  return true;
}

static void m0698_stop() {
  m0698_running = false;
}

static void m0698_routes() {
  extern WebServer server;
  server.on("/api/ap neighbour list/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap neighbour list", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap neighbour list/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap neighbour list");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap neighbour list/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0698_running ? 1 : 0) + ",\"count\":" +
                    String(m0698_count) + ",\"errors\":" + String(m0698_errors) + "}");
  });
}
