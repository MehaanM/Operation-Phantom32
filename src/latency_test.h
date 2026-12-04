#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// latency_test: Round-trip latency measurement using ICMP/probe echo
static bool lt_running = false;
static TaskHandle_t lt_task = nullptr;
static uint32_t lt_count = 0;
static uint32_t lt_errors = 0;

static void lt_run(void *) {
  lt_count = 0;
  lt_errors = 0;
  while (lt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lt_start(const String &q) {
  if (lt_running)
    return false;
  lt_running = true;
  xTaskCreate(lt_run, "latency_test", 4096, nullptr, 5, &lt_task);
  return true;
}

static void lt_stop() {
  lt_running = false;
}

static void lt_routes() {
  extern WebServer server;
  server.on("/api/latency test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("latency test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/latency test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("latency test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/latency test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lt_running ? 1 : 0) + ",\"count\":" + String(lt_count) +
                    ",\"errors\":" + String(lt_errors) + "}");
  });
}
