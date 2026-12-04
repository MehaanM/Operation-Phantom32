#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// kerberos_inject: Inject Kerberos AS-REQ frames with crafted options
static bool c3_056_running = false;
static TaskHandle_t c3_056_task = nullptr;
static uint32_t c3_056_count = 0;
static uint32_t c3_056_errors = 0;

static void c3_056_run(void *) {
  c3_056_count = 0;
  c3_056_errors = 0;
  while (c3_056_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_056_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_056_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_056_start(const String &q) {
  if (c3_056_running)
    return false;
  c3_056_running = true;
  xTaskCreate(c3_056_run, "kerberos_inject", 4096, nullptr, 5, &c3_056_task);
  return true;
}

static void c3_056_stop() {
  c3_056_running = false;
}

static void c3_056_routes() {
  extern WebServer server;
  server.on("/api/kerberos inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("kerberos inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/kerberos inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("kerberos inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/kerberos inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_056_running ? 1 : 0) + ",\"count\":" +
                    String(c3_056_count) + ",\"errors\":" + String(c3_056_errors) + "}");
  });
}
