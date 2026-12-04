#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ldap_inject: Inject LDAP queries to probe directory infrastructure
static bool li_running = false;
static TaskHandle_t li_task = nullptr;
static uint32_t li_count = 0;
static uint32_t li_errors = 0;

static void li_run(void *) {
  li_count = 0;
  li_errors = 0;
  while (li_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    li_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  li_task = nullptr;
  vTaskDelete(nullptr);
}

static bool li_start(const String &q) {
  if (li_running)
    return false;
  li_running = true;
  xTaskCreate(li_run, "ldap_inject", 4096, nullptr, 5, &li_task);
  return true;
}

static void li_stop() {
  li_running = false;
}

static void li_routes() {
  extern WebServer server;
  server.on("/api/ldap inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ldap inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ldap inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ldap inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ldap inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(li_running ? 1 : 0) + ",\"count\":" + String(li_count) +
                    ",\"errors\":" + String(li_errors) + "}");
  });
}
