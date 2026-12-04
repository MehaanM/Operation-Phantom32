#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// google_fast_pair_spoof: Spoof Google Fast Pair device advertisements
static bool gfps1_running = false;
static TaskHandle_t gfps1_task = nullptr;
static uint32_t gfps1_count = 0;
static uint32_t gfps1_errors = 0;

static void gfps1_run(void *) {
  gfps1_count = 0;
  gfps1_errors = 0;
  while (gfps1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gfps1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gfps1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gfps1_start(const String &q) {
  if (gfps1_running)
    return false;
  gfps1_running = true;
  xTaskCreate(gfps1_run, "google_fast_pair_spoof", 4096, nullptr, 5, &gfps1_task);
  return true;
}

static void gfps1_stop() {
  gfps1_running = false;
}

static void gfps1_routes() {
  extern WebServer server;
  server.on("/api/google fast pair spoof/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("google fast pair spoof", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/google fast pair spoof/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("google fast pair spoof");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/google fast pair spoof/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gfps1_running ? 1 : 0) + ",\"count\":" +
                    String(gfps1_count) + ",\"errors\":" + String(gfps1_errors) + "}");
  });
}
