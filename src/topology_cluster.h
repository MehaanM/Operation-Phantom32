#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// topology_cluster: Cluster topology by vendor, channel, and security
static bool m0735_running = false;
static TaskHandle_t m0735_task = nullptr;
static uint32_t m0735_count = 0;
static uint32_t m0735_errors = 0;

static void m0735_run(void *) {
  m0735_count = 0;
  m0735_errors = 0;
  while (m0735_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0735_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0735_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0735_start(const String &q) {
  if (m0735_running)
    return false;
  m0735_running = true;
  xTaskCreate(m0735_run, "topology_cluster", 4096, nullptr, 5, &m0735_task);
  return true;
}

static void m0735_stop() {
  m0735_running = false;
}

static void m0735_routes() {
  extern WebServer server;
  server.on("/api/topology cluster/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("topology cluster", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/topology cluster/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("topology cluster");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/topology cluster/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0735_running ? 1 : 0) + ",\"count\":" +
                    String(m0735_count) + ",\"errors\":" + String(m0735_errors) + "}");
  });
}
