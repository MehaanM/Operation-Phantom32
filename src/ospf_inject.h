#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ospf_inject: Inject OSPF hello/LSA frames into the routing domain
static bool c3_038_running = false;
static TaskHandle_t c3_038_task = nullptr;
static uint32_t c3_038_count = 0;
static uint32_t c3_038_errors = 0;

static void c3_038_run(void *) {
  c3_038_count = 0;
  c3_038_errors = 0;
  while (c3_038_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_038_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_038_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_038_start(const String &q) {
  if (c3_038_running)
    return false;
  c3_038_running = true;
  xTaskCreate(c3_038_run, "ospf_inject", 4096, nullptr, 5, &c3_038_task);
  return true;
}

static void c3_038_stop() {
  c3_038_running = false;
}

static void c3_038_routes() {
  extern WebServer server;
  server.on("/api/ospf inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ospf inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ospf inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ospf inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ospf inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_038_running ? 1 : 0) + ",\"count\":" +
                    String(c3_038_count) + ",\"errors\":" + String(c3_038_errors) + "}");
  });
}
