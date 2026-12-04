#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// uapsd_inject: Inject U-APSD trigger frames to test power-save behaviour
static bool ui3_running = false;
static TaskHandle_t ui3_task = nullptr;
static uint32_t ui3_count = 0;
static uint32_t ui3_errors = 0;

static void ui3_run(void *) {
  ui3_count = 0;
  ui3_errors = 0;
  while (ui3_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ui3_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ui3_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ui3_start(const String &q) {
  if (ui3_running)
    return false;
  ui3_running = true;
  xTaskCreate(ui3_run, "uapsd_inject", 4096, nullptr, 5, &ui3_task);
  return true;
}

static void ui3_stop() {
  ui3_running = false;
}

static void ui3_routes() {
  extern WebServer server;
  server.on("/api/uapsd inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("uapsd inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/uapsd inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("uapsd inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/uapsd inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ui3_running ? 1 : 0) + ",\"count\":" + String(ui3_count) +
                    ",\"errors\":" + String(ui3_errors) + "}");
  });
}
