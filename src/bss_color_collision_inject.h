#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bss_color_collision_inject: Inject frames to force BSS Color collision detection
static bool bcci_running = false;
static TaskHandle_t bcci_task = nullptr;
static uint32_t bcci_count = 0;
static uint32_t bcci_errors = 0;

static void bcci_run(void *) {
  bcci_count = 0;
  bcci_errors = 0;
  while (bcci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bcci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bcci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bcci_start(const String &q) {
  if (bcci_running)
    return false;
  bcci_running = true;
  xTaskCreate(bcci_run, "bss_color_collision_inject", 4096, nullptr, 5, &bcci_task);
  return true;
}

static void bcci_stop() {
  bcci_running = false;
}

static void bcci_routes() {
  extern WebServer server;
  server.on("/api/bss color collision inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bss color collision inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bss color collision inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bss color collision inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bss color collision inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bcci_running ? 1 : 0) + ",\"count\":" +
                    String(bcci_count) + ",\"errors\":" + String(bcci_errors) + "}");
  });
}
