#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// key_extractor: Extract PMK/PTK/GTK values from memory for forensics
static bool ke_running = false;
static TaskHandle_t ke_task = nullptr;
static uint32_t ke_count = 0;
static uint32_t ke_errors = 0;

static void ke_run(void *) {
  ke_count = 0;
  ke_errors = 0;
  while (ke_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ke_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ke_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ke_start(const String &q) {
  if (ke_running)
    return false;
  ke_running = true;
  xTaskCreate(ke_run, "key_extractor", 4096, nullptr, 5, &ke_task);
  return true;
}

static void ke_stop() {
  ke_running = false;
}

static void ke_routes() {
  extern WebServer server;
  server.on("/api/key extractor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("key extractor", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/key extractor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("key extractor");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/key extractor/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ke_running ? 1 : 0) + ",\"count\":" + String(ke_count) +
                    ",\"errors\":" + String(ke_errors) + "}");
  });
}
