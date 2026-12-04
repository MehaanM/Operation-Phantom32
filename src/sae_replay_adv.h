#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sae_replay_adv: Advanced SAE replay exploiting missing replay protection
static bool m0808_running = false;
static TaskHandle_t m0808_task = nullptr;
static uint32_t m0808_count = 0;
static uint32_t m0808_errors = 0;

static void m0808_run(void *) {
  m0808_count = 0;
  m0808_errors = 0;
  while (m0808_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0808_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0808_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0808_start(const String &q) {
  if (m0808_running)
    return false;
  m0808_running = true;
  xTaskCreate(m0808_run, "sae_replay_adv", 4096, nullptr, 5, &m0808_task);
  return true;
}

static void m0808_stop() {
  m0808_running = false;
}

static void m0808_routes() {
  extern WebServer server;
  server.on("/api/sae replay adv/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sae replay adv", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sae replay adv/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sae replay adv");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sae replay adv/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0808_running ? 1 : 0) + ",\"count\":" +
                    String(m0808_count) + ",\"errors\":" + String(m0808_errors) + "}");
  });
}
