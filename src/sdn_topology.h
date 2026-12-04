#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sdn_topology: Map SDN-controlled wireless network topology
static bool st2_running = false;
static TaskHandle_t st2_task = nullptr;
static uint32_t st2_count = 0;
static uint32_t st2_errors = 0;

static void st2_run(void *) {
  st2_count = 0;
  st2_errors = 0;
  while (st2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    st2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  st2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool st2_start(const String &q) {
  if (st2_running)
    return false;
  st2_running = true;
  xTaskCreate(st2_run, "sdn_topology", 4096, nullptr, 5, &st2_task);
  return true;
}

static void st2_stop() {
  st2_running = false;
}

static void st2_routes() {
  extern WebServer server;
  server.on("/api/sdn topology/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sdn topology", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sdn topology/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sdn topology");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sdn topology/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(st2_running ? 1 : 0) + ",\"count\":" + String(st2_count) +
                    ",\"errors\":" + String(st2_errors) + "}");
  });
}
