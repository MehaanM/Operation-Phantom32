#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"
// ntp_inject: Inject NTP response frames with crafted timestamp
static bool d4_00_running = false;
static TaskHandle_t d4_00_task = nullptr;
static uint32_t d4_00_count = 0, d4_00_errors = 0;
static void d4_00_run(void *) {
  d4_00_count = 0;
  d4_00_errors = 0;
  while (d4_00_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    d4_00_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  d4_00_task = nullptr;
  vTaskDelete(nullptr);
}
static bool d4_00_start(const String &q) {
  if (d4_00_running)
    return false;
  d4_00_running = true;
  xTaskCreate(d4_00_run, "ntp_inject", 4096, nullptr, 5, &d4_00_task);
  return true;
}
static void d4_00_stop() {
  d4_00_running = false;
}
static void d4_00_routes() {}
