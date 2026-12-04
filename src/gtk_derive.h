#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gtk_derive: Derive GTK from captured group handshake
static bool m0719_running = false;
static TaskHandle_t m0719_task = nullptr;
static uint32_t m0719_count = 0;
static uint32_t m0719_errors = 0;

static void m0719_run(void *) {
  m0719_count = 0;
  m0719_errors = 0;
  while (m0719_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0719_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0719_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0719_start(const String &q) {
  if (m0719_running)
    return false;
  m0719_running = true;
  xTaskCreate(m0719_run, "gtk_derive", 4096, nullptr, 5, &m0719_task);
  return true;
}

static void m0719_stop() {
  m0719_running = false;
}

static void m0719_routes() {
  extern WebServer server;
  server.on("/api/gtk derive/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gtk derive", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gtk derive/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gtk derive");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gtk derive/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0719_running ? 1 : 0) + ",\"count\":" +
                    String(m0719_count) + ",\"errors\":" + String(m0719_errors) + "}");
  });
}
