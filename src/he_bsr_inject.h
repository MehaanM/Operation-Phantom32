#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// he_bsr_inject: Inject Buffer Status Report frames to manipulate UL OFDMA
static bool hbi_running = false;
static TaskHandle_t hbi_task = nullptr;
static uint32_t hbi_count = 0;
static uint32_t hbi_errors = 0;

static void hbi_run(void *) {
  hbi_count = 0;
  hbi_errors = 0;
  while (hbi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hbi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hbi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hbi_start(const String &q) {
  if (hbi_running)
    return false;
  hbi_running = true;
  xTaskCreate(hbi_run, "he_bsr_inject", 4096, nullptr, 5, &hbi_task);
  return true;
}

static void hbi_stop() {
  hbi_running = false;
}

static void hbi_routes() {
  extern WebServer server;
  server.on("/api/he bsr inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("he bsr inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/he bsr inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("he bsr inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/he bsr inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hbi_running ? 1 : 0) + ",\"count\":" + String(hbi_count) +
                    ",\"errors\":" + String(hbi_errors) + "}");
  });
}
