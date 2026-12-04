#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ht_op_inject: Inject HT Operation IE changes
static bool hoi_running = false;
static TaskHandle_t hoi_task = nullptr;
static uint32_t hoi_count = 0;
static uint32_t hoi_errors = 0;

static void hoi_run(void *) {
  hoi_count = 0;
  hoi_errors = 0;
  while (hoi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    hoi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  hoi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool hoi_start(const String &q) {
  if (hoi_running)
    return false;
  hoi_running = true;
  xTaskCreate(hoi_run, "ht_op_inject", 4096, nullptr, 5, &hoi_task);
  return true;
}

static void hoi_stop() {
  hoi_running = false;
}

static void hoi_routes() {
  extern WebServer server;
  server.on("/api/ht op inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ht op inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ht op inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ht op inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ht op inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(hoi_running ? 1 : 0) + ",\"count\":" + String(hoi_count) +
                    ",\"errors\":" + String(hoi_errors) + "}");
  });
}
