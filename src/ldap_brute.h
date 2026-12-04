#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ldap_brute: Brute-force LDAP credentials against an Active Directory
static bool lb_running = false;
static TaskHandle_t lb_task = nullptr;
static uint32_t lb_count = 0;
static uint32_t lb_errors = 0;

static void lb_run(void *) {
  lb_count = 0;
  lb_errors = 0;
  while (lb_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    lb_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  lb_task = nullptr;
  vTaskDelete(nullptr);
}

static bool lb_start(const String &q) {
  if (lb_running)
    return false;
  lb_running = true;
  xTaskCreate(lb_run, "ldap_brute", 4096, nullptr, 5, &lb_task);
  return true;
}

static void lb_stop() {
  lb_running = false;
}

static void lb_routes() {
  extern WebServer server;
  server.on("/api/ldap brute/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ldap brute", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ldap brute/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ldap brute");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ldap brute/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(lb_running ? 1 : 0) + ",\"count\":" + String(lb_count) +
                    ",\"errors\":" + String(lb_errors) + "}");
  });
}
