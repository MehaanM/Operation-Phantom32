#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ibs_dfs_inject: Inject IBSS DFS IE to trigger DFS event handling
static bool m0652_running = false;
static TaskHandle_t m0652_task = nullptr;
static uint32_t m0652_count = 0;
static uint32_t m0652_errors = 0;

static void m0652_run(void *) {
  m0652_count = 0;
  m0652_errors = 0;
  while (m0652_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0652_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0652_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0652_start(const String &q) {
  if (m0652_running)
    return false;
  m0652_running = true;
  xTaskCreate(m0652_run, "ibs_dfs_inject", 4096, nullptr, 5, &m0652_task);
  return true;
}

static void m0652_stop() {
  m0652_running = false;
}

static void m0652_routes() {
  extern WebServer server;
  server.on("/api/ibs dfs inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ibs dfs inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ibs dfs inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ibs dfs inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ibs dfs inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0652_running ? 1 : 0) + ",\"count\":" +
                    String(m0652_count) + ",\"errors\":" + String(m0652_errors) + "}");
  });
}
