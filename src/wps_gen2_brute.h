#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wps_gen2_brute: WPS Pixie-Dust attack using E-S1/E-S2 nonces
static bool m0714_running = false;
static TaskHandle_t m0714_task = nullptr;
static uint32_t m0714_count = 0;
static uint32_t m0714_errors = 0;

static void m0714_run(void *) {
  m0714_count = 0;
  m0714_errors = 0;
  while (m0714_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0714_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0714_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0714_start(const String &q) {
  if (m0714_running)
    return false;
  m0714_running = true;
  xTaskCreate(m0714_run, "wps_gen2_brute", 4096, nullptr, 5, &m0714_task);
  return true;
}

static void m0714_stop() {
  m0714_running = false;
}

static void m0714_routes() {
  extern WebServer server;
  server.on("/api/wps gen2 brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wps gen2 brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wps gen2 brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wps gen2 brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wps gen2 brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0714_running ? 1 : 0) + ",\"count\":" +
                    String(m0714_count) + ",\"errors\":" + String(m0714_errors) + "}");
  });
}
