#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mld_inject: Inject MLD listener report frames for IPv6 multicast
static bool c3_046_running = false;
static TaskHandle_t c3_046_task = nullptr;
static uint32_t c3_046_count = 0;
static uint32_t c3_046_errors = 0;

static void c3_046_run(void *) {
  c3_046_count = 0;
  c3_046_errors = 0;
  while (c3_046_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_046_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_046_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_046_start(const String &q) {
  if (c3_046_running)
    return false;
  c3_046_running = true;
  xTaskCreate(c3_046_run, "mld_inject", 4096, nullptr, 5, &c3_046_task);
  return true;
}

static void c3_046_stop() {
  c3_046_running = false;
}

static void c3_046_routes() {
  extern WebServer server;
  server.on("/api/mld inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mld inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mld inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mld inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mld inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_046_running ? 1 : 0) + ",\"count\":" +
                    String(c3_046_count) + ",\"errors\":" + String(c3_046_errors) + "}");
  });
}
