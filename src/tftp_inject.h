#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// tftp_inject: Inject TFTP data frames to redirect firmware downloads
static bool c3_049_running = false;
static TaskHandle_t c3_049_task = nullptr;
static uint32_t c3_049_count = 0;
static uint32_t c3_049_errors = 0;

static void c3_049_run(void *) {
  c3_049_count = 0;
  c3_049_errors = 0;
  while (c3_049_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_049_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_049_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_049_start(const String &q) {
  if (c3_049_running)
    return false;
  c3_049_running = true;
  xTaskCreate(c3_049_run, "tftp_inject", 4096, nullptr, 5, &c3_049_task);
  return true;
}

static void c3_049_stop() {
  c3_049_running = false;
}

static void c3_049_routes() {
  extern WebServer server;
  server.on("/api/tftp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("tftp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tftp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("tftp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tftp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_049_running ? 1 : 0) + ",\"count\":" +
                    String(c3_049_count) + ",\"errors\":" + String(c3_049_errors) + "}");
  });
}
