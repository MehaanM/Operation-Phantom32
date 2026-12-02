#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// zigbee_assoc_inject: Inject Zigbee association request frames
static bool m0844_running = false;
static TaskHandle_t m0844_task = nullptr;
static uint32_t m0844_count = 0;
static uint32_t m0844_errors = 0;

static void m0844_run(void *) {
  m0844_count = 0;
  m0844_errors = 0;
  while (m0844_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0844_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0844_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0844_start(const String &q) {
  if (m0844_running)
    return false;
  m0844_running = true;
  xTaskCreate(m0844_run, "zigbee_assoc_inject", 4096, nullptr, 5, &m0844_task);
  return true;
}

static void m0844_stop() {
  m0844_running = false;
}

static void m0844_routes() {
  extern WebServer server;
  server.on("/api/zigbee assoc inject/start", HTTP_POST, []() {
    bool ok = tool_start("zigbee assoc inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/zigbee assoc inject/stop", HTTP_POST, []() {
    tool_stop("zigbee assoc inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/zigbee assoc inject/status", HTTP_GET, []() {
    server.send(200, "application/json",
                "{\"running\":" + String(m0844_running ? 1 : 0) + ",\"count\":" +
                    String(m0844_count) + ",\"errors\":" + String(m0844_errors) + "}");
  });
}
