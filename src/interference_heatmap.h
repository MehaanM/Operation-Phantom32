#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// interference_heatmap: Heatmap of interference sources across the channel
static bool m0900_running = false;
static TaskHandle_t m0900_task = nullptr;
static uint32_t m0900_count = 0;
static uint32_t m0900_errors = 0;

static void m0900_run(void *) {
  m0900_count = 0;
  m0900_errors = 0;
  while (m0900_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0900_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0900_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0900_start(const String &q) {
  if (m0900_running)
    return false;
  m0900_running = true;
  xTaskCreate(m0900_run, "interference_heatmap", 4096, nullptr, 5, &m0900_task);
  return true;
}

static void m0900_stop() {
  m0900_running = false;
}

static void m0900_routes() {
  extern WebServer server;
  server.on("/api/interference heatmap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("interference heatmap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/interference heatmap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("interference heatmap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/interference heatmap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0900_running ? 1 : 0) + ",\"count\":" +
                    String(m0900_count) + ",\"errors\":" + String(m0900_errors) + "}");
  });
}
