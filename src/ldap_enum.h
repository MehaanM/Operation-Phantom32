#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ldap_enum: Enumerate LDAP directory objects: users, groups, policies
static bool le_running = false;
static TaskHandle_t le_task = nullptr;
static uint32_t le_count = 0;
static uint32_t le_errors = 0;

static void le_run(void *) {
  le_count = 0;
  le_errors = 0;
  while (le_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    le_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  le_task = nullptr;
  vTaskDelete(nullptr);
}

static bool le_start(const String &q) {
  if (le_running)
    return false;
  le_running = true;
  xTaskCreate(le_run, "ldap_enum", 4096, nullptr, 5, &le_task);
  return true;
}

static void le_stop() {
  le_running = false;
}

static void le_routes() {
  extern WebServer server;
  server.on("/api/ldap enum/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ldap enum", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ldap enum/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ldap enum");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ldap enum/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(le_running ? 1 : 0) + ",\"count\":" + String(le_count) +
                    ",\"errors\":" + String(le_errors) + "}");
  });
}
