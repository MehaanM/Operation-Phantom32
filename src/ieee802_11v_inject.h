#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ieee802_11v_inject: Inject 802.11v WNM action frames
static bool i1i2_running = false;
static TaskHandle_t i1i2_task = nullptr;
static uint32_t i1i2_count = 0;
static uint32_t i1i2_errors = 0;

static void i1i2_run(void *) {
  i1i2_count = 0;
  i1i2_errors = 0;
  while (i1i2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    i1i2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  i1i2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool i1i2_start(const String &q) {
  if (i1i2_running)
    return false;
  i1i2_running = true;
  xTaskCreate(i1i2_run, "ieee802_11v_inject", 4096, nullptr, 5, &i1i2_task);
  return true;
}

static void i1i2_stop() {
  i1i2_running = false;
}

static void i1i2_routes() {
  extern WebServer server;
  server.on("/api/ieee802 11v inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ieee802 11v inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ieee802 11v inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ieee802 11v inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ieee802 11v inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(i1i2_running ? 1 : 0) + ",\"count\":" +
                    String(i1i2_count) + ",\"errors\":" + String(i1i2_errors) + "}");
  });
}
