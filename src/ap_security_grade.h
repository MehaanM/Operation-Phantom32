#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_security_grade: Letter-grade security rating for each observed AP
static bool m0695_running = false;
static TaskHandle_t m0695_task = nullptr;
static uint32_t m0695_count = 0;
static uint32_t m0695_errors = 0;

static void m0695_run(void *) {
  m0695_count = 0;
  m0695_errors = 0;
  while (m0695_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0695_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0695_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0695_start(const String &q) {
  if (m0695_running)
    return false;
  m0695_running = true;
  xTaskCreate(m0695_run, "ap_security_grade", 4096, nullptr, 5, &m0695_task);
  return true;
}

static void m0695_stop() {
  m0695_running = false;
}

static void m0695_routes() {
  extern WebServer server;
  server.on("/api/ap security grade/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap security grade", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap security grade/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap security grade");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap security grade/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0695_running ? 1 : 0) + ",\"count\":" +
                    String(m0695_count) + ",\"errors\":" + String(m0695_errors) + "}");
  });
}
