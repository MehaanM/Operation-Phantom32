#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// arp_inject: Inject gratuitous ARP frames to poison neighbor caches
static bool ai1_running = false;
static TaskHandle_t ai1_task = nullptr;
static uint32_t ai1_count = 0;
static uint32_t ai1_errors = 0;

static void ai1_run(void *) {
  ai1_count = 0;
  ai1_errors = 0;
  while (ai1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ai1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ai1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ai1_start(const String &q) {
  if (ai1_running)
    return false;
  ai1_running = true;
  xTaskCreate(ai1_run, "arp_inject", 4096, nullptr, 5, &ai1_task);
  return true;
}

static void ai1_stop() {
  ai1_running = false;
}

static void ai1_routes() {
  extern WebServer server;
  server.on("/api/arp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("arp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/arp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("arp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/arp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ai1_running ? 1 : 0) + ",\"count\":" + String(ai1_count) +
                    ",\"errors\":" + String(ai1_errors) + "}");
  });
}
