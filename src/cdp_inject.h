#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// cdp_inject: Inject CDP frames spoofing Cisco device identity
static bool c3_017_running = false;
static TaskHandle_t c3_017_task = nullptr;
static uint32_t c3_017_count = 0;
static uint32_t c3_017_errors = 0;

static void c3_017_run(void *) {
  c3_017_count = 0;
  c3_017_errors = 0;
  while (c3_017_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_017_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_017_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_017_start(const String &q) {
  if (c3_017_running)
    return false;
  c3_017_running = true;
  xTaskCreate(c3_017_run, "cdp_inject", 4096, nullptr, 5, &c3_017_task);
  return true;
}

static void c3_017_stop() {
  c3_017_running = false;
}

static void c3_017_routes() {
  extern WebServer server;
  server.on("/api/cdp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("cdp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/cdp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("cdp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/cdp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_017_running ? 1 : 0) + ",\"count\":" +
                    String(c3_017_count) + ",\"errors\":" + String(c3_017_errors) + "}");
  });
}
