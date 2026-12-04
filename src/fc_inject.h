#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// fc_inject: Inject frames with arbitrary Frame Control field values
static bool fi1_running = false;
static TaskHandle_t fi1_task = nullptr;
static uint32_t fi1_count = 0;
static uint32_t fi1_errors = 0;

static void fi1_run(void *) {
  fi1_count = 0;
  fi1_errors = 0;
  while (fi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fi1_start(const String &q) {
  if (fi1_running)
    return false;
  fi1_running = true;
  xTaskCreate(fi1_run, "fc_inject", 4096, nullptr, 5, &fi1_task);
  return true;
}

static void fi1_stop() {
  fi1_running = false;
}

static void fi1_routes() {
  extern WebServer server;
  server.on("/api/fc inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("fc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/fc inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("fc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fc inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fi1_running ? 1 : 0) + ",\"count\":" + String(fi1_count) +
                    ",\"errors\":" + String(fi1_errors) + "}");
  });
}
