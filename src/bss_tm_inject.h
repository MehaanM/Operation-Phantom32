#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// bss_tm_inject: Inject BSS Transition Management requests with crafted neighbor lists
static bool bti_running = false;
static TaskHandle_t bti_task = nullptr;
static uint32_t bti_count = 0;
static uint32_t bti_errors = 0;

static void bti_run(void *) {
  bti_count = 0;
  bti_errors = 0;
  while (bti_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    bti_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bti_task = nullptr;
  vTaskDelete(nullptr);
}

static bool bti_start(const String &q) {
  if (bti_running)
    return false;
  bti_running = true;
  xTaskCreate(bti_run, "bss_tm_inject", 4096, nullptr, 5, &bti_task);
  return true;
}

static void bti_stop() {
  bti_running = false;
}

static void bti_routes() {
  extern WebServer server;
  server.on("/api/bss tm inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("bss tm inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/bss tm inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("bss tm inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/bss tm inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(bti_running ? 1 : 0) + ",\"count\":" + String(bti_count) +
                    ",\"errors\":" + String(bti_errors) + "}");
  });
}
