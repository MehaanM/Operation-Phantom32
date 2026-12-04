#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sae_dict_attack: Dictionary attack on WPA3-SAE commit frames
static bool m0807_running = false;
static TaskHandle_t m0807_task = nullptr;
static uint32_t m0807_count = 0;
static uint32_t m0807_errors = 0;

static void m0807_run(void *) {
  m0807_count = 0;
  m0807_errors = 0;
  while (m0807_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0807_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0807_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0807_start(const String &q) {
  if (m0807_running)
    return false;
  m0807_running = true;
  xTaskCreate(m0807_run, "sae_dict_attack", 4096, nullptr, 5, &m0807_task);
  return true;
}

static void m0807_stop() {
  m0807_running = false;
}

static void m0807_routes() {
  extern WebServer server;
  server.on("/api/sae dict attack/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sae dict attack", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sae dict attack/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sae dict attack");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sae dict attack/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0807_running ? 1 : 0) + ",\"count\":" +
                    String(m0807_count) + ",\"errors\":" + String(m0807_errors) + "}");
  });
}
