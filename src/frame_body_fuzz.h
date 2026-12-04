#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_body_fuzz: Fuzz frame body content with random and boundary values
static bool m0752_running = false;
static TaskHandle_t m0752_task = nullptr;
static uint32_t m0752_count = 0;
static uint32_t m0752_errors = 0;

static void m0752_run(void *) {
  m0752_count = 0;
  m0752_errors = 0;
  while (m0752_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0752_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0752_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0752_start(const String &q) {
  if (m0752_running)
    return false;
  m0752_running = true;
  xTaskCreate(m0752_run, "frame_body_fuzz", 4096, nullptr, 5, &m0752_task);
  return true;
}

static void m0752_stop() {
  m0752_running = false;
}

static void m0752_routes() {
  extern WebServer server;
  server.on("/api/frame body fuzz/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame body fuzz", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame body fuzz/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame body fuzz");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame body fuzz/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0752_running ? 1 : 0) + ",\"count\":" +
                    String(m0752_count) + ",\"errors\":" + String(m0752_errors) + "}");
  });
}
