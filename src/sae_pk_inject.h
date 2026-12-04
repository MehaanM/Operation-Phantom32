#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sae_pk_inject: Inject SAE-PK (Public Key) authentication frames
static bool m0725_running = false;
static TaskHandle_t m0725_task = nullptr;
static uint32_t m0725_count = 0;
static uint32_t m0725_errors = 0;

static void m0725_run(void *) {
  m0725_count = 0;
  m0725_errors = 0;
  while (m0725_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0725_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0725_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0725_start(const String &q) {
  if (m0725_running)
    return false;
  m0725_running = true;
  xTaskCreate(m0725_run, "sae_pk_inject", 4096, nullptr, 5, &m0725_task);
  return true;
}

static void m0725_stop() {
  m0725_running = false;
}

static void m0725_routes() {
  extern WebServer server;
  server.on("/api/sae pk inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sae pk inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sae pk inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sae pk inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sae pk inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0725_running ? 1 : 0) + ",\"count\":" +
                    String(m0725_count) + ",\"errors\":" + String(m0725_errors) + "}");
  });
}
