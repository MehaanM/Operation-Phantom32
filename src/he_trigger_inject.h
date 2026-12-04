#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// he_trigger_inject: Inject HE trigger frames for OFDMA resource unit allocation
static bool hti_running = false;
static TaskHandle_t hti_task = nullptr;
static uint32_t hti_count = 0;
static uint32_t hti_errors = 0;

static void hti_run(void *) {
  hti_count = 0;
  hti_errors = 0;
  while (hti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hti_start(const String &q) {
  if (hti_running)
    return false;
  hti_running = true;
  xTaskCreate(hti_run, "he_trigger_inject", 4096, nullptr, 5, &hti_task);
  return true;
}

static void hti_stop() {
  hti_running = false;
}

static void hti_routes() {
  extern WebServer server;
  server.on("/api/he trigger inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("he trigger inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/he trigger inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("he trigger inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/he trigger inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hti_running ? 1 : 0) + ",\"count\":" + String(hti_count) +
                    ",\"errors\":" + String(hti_errors) + "}");
  });
}
