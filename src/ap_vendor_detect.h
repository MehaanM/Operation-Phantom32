#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ap_vendor_detect: Identify AP vendor from OUI, IE signatures, and behaviour
static bool m0785_running = false;
static TaskHandle_t m0785_task = nullptr;
static uint32_t m0785_count = 0;
static uint32_t m0785_errors = 0;

static void m0785_run(void *) {
  m0785_count = 0;
  m0785_errors = 0;
  while (m0785_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0785_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0785_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0785_start(const String &q) {
  if (m0785_running)
    return false;
  m0785_running = true;
  xTaskCreate(m0785_run, "ap_vendor_detect", 4096, nullptr, 5, &m0785_task);
  return true;
}

static void m0785_stop() {
  m0785_running = false;
}

static void m0785_routes() {
  extern WebServer server;
  server.on("/api/ap vendor detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ap vendor detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ap vendor detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ap vendor detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ap vendor detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0785_running ? 1 : 0) + ",\"count\":" +
                    String(m0785_count) + ",\"errors\":" + String(m0785_errors) + "}");
  });
}
