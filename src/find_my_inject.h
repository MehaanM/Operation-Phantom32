#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// find_my_inject: Inject Apple Find My advertisement frames
static bool fmi_running = false;
static TaskHandle_t fmi_task = nullptr;
static uint32_t fmi_count = 0;
static uint32_t fmi_errors = 0;

static void fmi_run(void *) {
  fmi_count = 0;
  fmi_errors = 0;
  while (fmi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fmi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fmi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fmi_start(const String &q) {
  if (fmi_running)
    return false;
  fmi_running = true;
  xTaskCreate(fmi_run, "find_my_inject", 4096, nullptr, 5, &fmi_task);
  return true;
}

static void fmi_stop() {
  fmi_running = false;
}

static void fmi_routes() {
  extern WebServer server;
  server.on("/api/find my inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("find my inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/find my inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("find my inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/find my inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fmi_running ? 1 : 0) + ",\"count\":" + String(fmi_count) +
                    ",\"errors\":" + String(fmi_errors) + "}");
  });
}
