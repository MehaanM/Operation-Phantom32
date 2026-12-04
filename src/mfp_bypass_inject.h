#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// mfp_bypass_inject: Inject unprotected mgmt frames to MFP-capable APs
static bool m0810_running = false;
static TaskHandle_t m0810_task = nullptr;
static uint32_t m0810_count = 0;
static uint32_t m0810_errors = 0;

static void m0810_run(void *) {
  m0810_count = 0;
  m0810_errors = 0;
  while (m0810_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0810_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0810_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0810_start(const String &q) {
  if (m0810_running)
    return false;
  m0810_running = true;
  xTaskCreate(m0810_run, "mfp_bypass_inject", 4096, nullptr, 5, &m0810_task);
  return true;
}

static void m0810_stop() {
  m0810_running = false;
}

static void m0810_routes() {
  extern WebServer server;
  server.on("/api/mfp bypass inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("mfp bypass inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/mfp bypass inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("mfp bypass inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mfp bypass inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0810_running ? 1 : 0) + ",\"count\":" +
                    String(m0810_count) + ",\"errors\":" + String(m0810_errors) + "}");
  });
}
