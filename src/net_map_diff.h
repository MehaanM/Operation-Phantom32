#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// net_map_diff: Diff two network map snapshots to show topology changes
static bool m0732_running = false;
static TaskHandle_t m0732_task = nullptr;
static uint32_t m0732_count = 0;
static uint32_t m0732_errors = 0;

static void m0732_run(void *) {
  m0732_count = 0;
  m0732_errors = 0;
  while (m0732_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0732_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0732_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0732_start(const String &q) {
  if (m0732_running)
    return false;
  m0732_running = true;
  xTaskCreate(m0732_run, "net_map_diff", 4096, nullptr, 5, &m0732_task);
  return true;
}

static void m0732_stop() {
  m0732_running = false;
}

static void m0732_routes() {
  extern WebServer server;
  server.on("/api/net map diff/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("net map diff", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/net map diff/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("net map diff");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/net map diff/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0732_running ? 1 : 0) + ",\"count\":" +
                    String(m0732_count) + ",\"errors\":" + String(m0732_errors) + "}");
  });
}
