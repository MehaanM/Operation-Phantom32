#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// transition_disable_inject: Inject Transition Disable IEs to lock out WPA3 downgrade
static bool m0809_running = false;
static TaskHandle_t m0809_task = nullptr;
static uint32_t m0809_count = 0;
static uint32_t m0809_errors = 0;

static void m0809_run(void *) {
  m0809_count = 0;
  m0809_errors = 0;
  while (m0809_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0809_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0809_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0809_start(const String &q) {
  if (m0809_running)
    return false;
  m0809_running = true;
  xTaskCreate(m0809_run, "transition_disable_inject", 4096, nullptr, 5, &m0809_task);
  return true;
}

static void m0809_stop() {
  m0809_running = false;
}

static void m0809_routes() {
  extern WebServer server;
  server.on("/api/transition disable inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("transition disable inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/transition disable inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("transition disable inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/transition disable inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0809_running ? 1 : 0) + ",\"count\":" +
                    String(m0809_count) + ",\"errors\":" + String(m0809_errors) + "}");
  });
}
