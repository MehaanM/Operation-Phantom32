#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// rogue_radius: Host a rogue RADIUS server for enterprise credential capture
static bool rr1_running = false;
static TaskHandle_t rr1_task = nullptr;
static uint32_t rr1_count = 0;
static uint32_t rr1_errors = 0;

static void rr1_run(void *) {
  rr1_count = 0;
  rr1_errors = 0;
  while (rr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rr1_start(const String &q) {
  if (rr1_running)
    return false;
  rr1_running = true;
  xTaskCreate(rr1_run, "rogue_radius", 4096, nullptr, 5, &rr1_task);
  return true;
}

static void rr1_stop() {
  rr1_running = false;
}

static void rr1_routes() {
  extern WebServer server;
  server.on("/api/rogue radius/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rogue radius", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rogue radius/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rogue radius");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rogue radius/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rr1_running ? 1 : 0) + ",\"count\":" + String(rr1_count) +
                    ",\"errors\":" + String(rr1_errors) + "}");
  });
}
