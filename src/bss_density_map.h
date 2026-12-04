#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bss_density_map: Map BSS density across the spectrum and geography
static bool m0744_running = false;
static TaskHandle_t m0744_task = nullptr;
static uint32_t m0744_count = 0;
static uint32_t m0744_errors = 0;

static void m0744_run(void *) {
  m0744_count = 0;
  m0744_errors = 0;
  while (m0744_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0744_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0744_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0744_start(const String &q) {
  if (m0744_running)
    return false;
  m0744_running = true;
  xTaskCreate(m0744_run, "bss_density_map", 4096, nullptr, 5, &m0744_task);
  return true;
}

static void m0744_stop() {
  m0744_running = false;
}

static void m0744_routes() {
  extern WebServer server;
  server.on("/api/bss density map/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bss density map", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bss density map/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bss density map");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bss density map/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0744_running ? 1 : 0) + ",\"count\":" +
                    String(m0744_count) + ",\"errors\":" + String(m0744_errors) + "}");
  });
}
