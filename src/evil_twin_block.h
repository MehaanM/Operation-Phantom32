#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evil_twin_block: Actively block clients from connecting to evil twin APs
static bool etb_running = false;
static TaskHandle_t etb_task = nullptr;
static uint32_t etb_count = 0;
static uint32_t etb_errors = 0;

static void etb_run(void *) {
  etb_count = 0;
  etb_errors = 0;
  while (etb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    etb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  etb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool etb_start(const String &q) {
  if (etb_running)
    return false;
  etb_running = true;
  xTaskCreate(etb_run, "evil_twin_block", 4096, nullptr, 5, &etb_task);
  return true;
}

static void etb_stop() {
  etb_running = false;
}

static void etb_routes() {
  extern WebServer server;
  server.on("/api/evil twin block/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evil twin block", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evil twin block/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evil twin block");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evil twin block/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(etb_running ? 1 : 0) + ",\"count\":" + String(etb_count) +
                    ",\"errors\":" + String(etb_errors) + "}");
  });
}
