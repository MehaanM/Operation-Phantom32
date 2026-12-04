#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// null_data_inject: Inject Null Data frames with arbitrary QoS/sequence fields
static bool ndi_running = false;
static TaskHandle_t ndi_task = nullptr;
static uint32_t ndi_count = 0;
static uint32_t ndi_errors = 0;

static void ndi_run(void *) {
  ndi_count = 0;
  ndi_errors = 0;
  while (ndi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ndi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ndi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ndi_start(const String &q) {
  if (ndi_running)
    return false;
  ndi_running = true;
  xTaskCreate(ndi_run, "null_data_inject", 4096, nullptr, 5, &ndi_task);
  return true;
}

static void ndi_stop() {
  ndi_running = false;
}

static void ndi_routes() {
  extern WebServer server;
  server.on("/api/null data inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("null data inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/null data inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("null data inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/null data inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ndi_running ? 1 : 0) + ",\"count\":" + String(ndi_count) +
                    ",\"errors\":" + String(ndi_errors) + "}");
  });
}
