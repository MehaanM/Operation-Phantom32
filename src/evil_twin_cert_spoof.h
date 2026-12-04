#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_cert_spoof: Spoof a real AP's EAP-TLS certificate in an evil twin
static bool etcs_running = false;
static TaskHandle_t etcs_task = nullptr;
static uint32_t etcs_count = 0;
static uint32_t etcs_errors = 0;

static void etcs_run(void *) {
  etcs_count = 0;
  etcs_errors = 0;
  while (etcs_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    etcs_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  etcs_task = nullptr;
  vTaskDelete(nullptr);
}

static bool etcs_start(const String &q) {
  if (etcs_running)
    return false;
  etcs_running = true;
  xTaskCreate(etcs_run, "evil_twin_cert_spoof", 4096, nullptr, 5, &etcs_task);
  return true;
}

static void etcs_stop() {
  etcs_running = false;
}

static void etcs_routes() {
  extern WebServer server;
  server.on("/api/evil twin cert spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin cert spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin cert spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin cert spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin cert spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(etcs_running ? 1 : 0) + ",\"count\":" +
                    String(etcs_count) + ",\"errors\":" + String(etcs_errors) + "}");
  });
}
