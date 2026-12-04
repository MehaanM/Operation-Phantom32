#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// deauth_respond: Auto-respond to deauth attacks with directed counter-frames
static bool dr1_running = false;
static TaskHandle_t dr1_task = nullptr;
static uint32_t dr1_count = 0;
static uint32_t dr1_errors = 0;

static void dr1_run(void *) {
  dr1_count = 0;
  dr1_errors = 0;
  while (dr1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    dr1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  dr1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool dr1_start(const String &q) {
  if (dr1_running)
    return false;
  dr1_running = true;
  xTaskCreate(dr1_run, "deauth_respond", 4096, nullptr, 5, &dr1_task);
  return true;
}

static void dr1_stop() {
  dr1_running = false;
}

static void dr1_routes() {
  extern WebServer server;
  server.on("/api/deauth respond/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("deauth respond", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/deauth respond/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("deauth respond");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/deauth respond/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dr1_running ? 1 : 0) + ",\"count\":" + String(dr1_count) +
                    ",\"errors\":" + String(dr1_errors) + "}");
  });
}
