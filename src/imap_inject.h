#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// imap_inject: Inject IMAP response frames into mail sessions
static bool c3_053_running = false;
static TaskHandle_t c3_053_task = nullptr;
static uint32_t c3_053_count = 0;
static uint32_t c3_053_errors = 0;

static void c3_053_run(void *) {
  c3_053_count = 0;
  c3_053_errors = 0;
  while (c3_053_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_053_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_053_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_053_start(const String &q) {
  if (c3_053_running)
    return false;
  c3_053_running = true;
  xTaskCreate(c3_053_run, "imap_inject", 4096, nullptr, 5, &c3_053_task);
  return true;
}

static void c3_053_stop() {
  c3_053_running = false;
}

static void c3_053_routes() {
  extern WebServer server;
  server.on("/api/imap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("imap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/imap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("imap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/imap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_053_running ? 1 : 0) + ",\"count\":" +
                    String(c3_053_count) + ",\"errors\":" + String(c3_053_errors) + "}");
  });
}
