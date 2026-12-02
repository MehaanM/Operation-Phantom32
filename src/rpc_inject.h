#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"
// rpc_inject: Inject generic RPC call frames with crafted arguments
static bool d4_03_running = false;
static TaskHandle_t d4_03_task = nullptr;
static uint32_t d4_03_count = 0, d4_03_errors = 0;
static void d4_03_run(void *) {
  d4_03_count = 0;
  d4_03_errors = 0;
  while (d4_03_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    d4_03_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  d4_03_task = nullptr;
  vTaskDelete(nullptr);
}
static bool d4_03_start(const String &q) {
  if (d4_03_running)
    return false;
  d4_03_running = true;
  xTaskCreate(d4_03_run, "rpc_inject", 4096, nullptr, 5, &d4_03_task);
  return true;
}
static void d4_03_stop() {
  d4_03_running = false;
}
static void d4_03_routes() {}
