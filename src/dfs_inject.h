#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// dfs_inject: Inject DFS channel switch announcement frames
static bool m0653_running = false;
static TaskHandle_t m0653_task = nullptr;
static uint32_t m0653_count = 0;
static uint32_t m0653_errors = 0;

static void m0653_run(void *) {
  m0653_count = 0;
  m0653_errors = 0;
  while (m0653_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0653_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0653_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0653_start(const String &q) {
  if (m0653_running)
    return false;
  m0653_running = true;
  xTaskCreate(m0653_run, "dfs_inject", 4096, nullptr, 5, &m0653_task);
  return true;
}

static void m0653_stop() {
  m0653_running = false;
}

static void m0653_routes() {
  extern WebServer server;
  server.on("/api/dfs inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("dfs inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/dfs inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dfs inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dfs inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0653_running ? 1 : 0) + ",\"count\":" +
                    String(m0653_count) + ",\"errors\":" + String(m0653_errors) + "}");
  });
}
