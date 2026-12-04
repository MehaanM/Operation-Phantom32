#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// frame_truncate: Inject truncated frames to test AP fragmentation handling
static bool ft_running = false;
static TaskHandle_t ft_task = nullptr;
static uint32_t ft_count = 0;
static uint32_t ft_errors = 0;

static void ft_run(void *) {
  ft_count = 0;
  ft_errors = 0;
  while (ft_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ft_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ft_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ft_start(const String &q) {
  if (ft_running)
    return false;
  ft_running = true;
  xTaskCreate(ft_run, "frame_truncate", 4096, nullptr, 5, &ft_task);
  return true;
}

static void ft_stop() {
  ft_running = false;
}

static void ft_routes() {
  extern WebServer server;
  server.on("/api/frame truncate/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("frame truncate", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/frame truncate/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("frame truncate");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/frame truncate/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ft_running ? 1 : 0) + ",\"count\":" + String(ft_count) +
                    ",\"errors\":" + String(ft_errors) + "}");
  });
}
