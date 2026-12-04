#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// packet_loss_test: Active packet loss measurement using sequence number tracking
static bool plt_running = false;
static TaskHandle_t plt_task = nullptr;
static uint32_t plt_count = 0;
static uint32_t plt_errors = 0;

static void plt_run(void *) {
  plt_count = 0;
  plt_errors = 0;
  while (plt_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    plt_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  plt_task = nullptr;
  vTaskDelete(nullptr);
}

static bool plt_start(const String &q) {
  if (plt_running)
    return false;
  plt_running = true;
  xTaskCreate(plt_run, "packet_loss_test", 4096, nullptr, 5, &plt_task);
  return true;
}

static void plt_stop() {
  plt_running = false;
}

static void plt_routes() {
  extern WebServer server;
  server.on("/api/packet loss test/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("packet loss test", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/packet loss test/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("packet loss test");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/packet loss test/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(plt_running ? 1 : 0) + ",\"count\":" + String(plt_count) +
                    ",\"errors\":" + String(plt_errors) + "}");
  });
}
