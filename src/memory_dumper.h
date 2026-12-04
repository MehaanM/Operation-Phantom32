#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// memory_dumper: Dump ESP32 RAM/PSRAM contents via serial for forensics
static bool md_running = false;
static TaskHandle_t md_task = nullptr;
static uint32_t md_count = 0;
static uint32_t md_errors = 0;

static void md_run(void *) {
  md_count = 0;
  md_errors = 0;
  while (md_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    md_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  md_task = nullptr;
  vTaskDelete(nullptr);
}

static bool md_start(const String &q) {
  if (md_running)
    return false;
  md_running = true;
  xTaskCreate(md_run, "memory_dumper", 4096, nullptr, 5, &md_task);
  return true;
}

static void md_stop() {
  md_running = false;
}

static void md_routes() {
  extern WebServer server;
  server.on("/api/memory dumper/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("memory dumper", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/memory dumper/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("memory dumper");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/memory dumper/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(md_running ? 1 : 0) + ",\"count\":" + String(md_count) +
                    ",\"errors\":" + String(md_errors) + "}");
  });
}
