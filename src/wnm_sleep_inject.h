#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// wnm_sleep_inject: Inject WNM Sleep Mode request frames
static bool wsi_running = false;
static TaskHandle_t wsi_task = nullptr;
static uint32_t wsi_count = 0;
static uint32_t wsi_errors = 0;

static void wsi_run(void *) {
  wsi_count = 0;
  wsi_errors = 0;
  while (wsi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    wsi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  wsi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wsi_start(const String &q) {
  if (wsi_running)
    return false;
  wsi_running = true;
  xTaskCreate(wsi_run, "wnm_sleep_inject", 4096, nullptr, 5, &wsi_task);
  return true;
}

static void wsi_stop() {
  wsi_running = false;
}

static void wsi_routes() {
  extern WebServer server;
  server.on("/api/wnm sleep inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("wnm sleep inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wnm sleep inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("wnm sleep inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wnm sleep inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(wsi_running ? 1 : 0) + ",\"count\":" + String(wsi_count) +
                    ",\"errors\":" + String(wsi_errors) + "}");
  });
}
