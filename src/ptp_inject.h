#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"
// ptp_inject: Inject PTP/IEEE 1588 sync frames to manipulate clocks
static bool d4_01_running = false;
static TaskHandle_t d4_01_task = nullptr;
static uint32_t d4_01_count = 0, d4_01_errors = 0;
static void d4_01_run(void *) {
  d4_01_count = 0;
  d4_01_errors = 0;
  while (d4_01_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    d4_01_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  d4_01_task = nullptr;
  vTaskDelete(nullptr);
}
static bool d4_01_start(const String &q) {
  if (d4_01_running)
    return false;
  d4_01_running = true;
  xTaskCreate(d4_01_run, "ptp_inject", 4096, nullptr, 5, &d4_01_task);
  return true;
}
static void d4_01_stop() {
  d4_01_running = false;
}
static void d4_01_routes() {}
