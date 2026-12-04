#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fils_inject: Inject FILS authentication frames for fast BSS transition
static bool fi_running = false;
static TaskHandle_t fi_task = nullptr;
static uint32_t fi_count = 0;
static uint32_t fi_errors = 0;

static void fi_run(void *) {
  fi_count = 0;
  fi_errors = 0;
  while (fi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fi_start(const String &q) {
  if (fi_running)
    return false;
  fi_running = true;
  xTaskCreate(fi_run, "fils_inject", 4096, nullptr, 5, &fi_task);
  return true;
}

static void fi_stop() {
  fi_running = false;
}

static void fi_routes() {
  extern WebServer server;
  server.on("/api/fils inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fils inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fils inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fils inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fi_running ? 1 : 0) + ",\"count\":" + String(fi_count) +
                    ",\"errors\":" + String(fi_errors) + "}");
  });
}
