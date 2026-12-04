#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ru_alloc_inject: Inject resource unit allocation frames for OFDMA manipulation
static bool rai_running = false;
static TaskHandle_t rai_task = nullptr;
static uint32_t rai_count = 0;
static uint32_t rai_errors = 0;

static void rai_run(void *) {
  rai_count = 0;
  rai_errors = 0;
  while (rai_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    rai_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  rai_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rai_start(const String &q) {
  if (rai_running)
    return false;
  rai_running = true;
  xTaskCreate(rai_run, "ru_alloc_inject", 4096, nullptr, 5, &rai_task);
  return true;
}

static void rai_stop() {
  rai_running = false;
}

static void rai_routes() {
  extern WebServer server;
  server.on("/api/ru alloc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ru alloc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ru alloc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ru alloc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ru alloc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rai_running ? 1 : 0) + ",\"count\":" + String(rai_count) +
                    ",\"errors\":" + String(rai_errors) + "}");
  });
}
