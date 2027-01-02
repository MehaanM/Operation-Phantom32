#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_heap_caps.h>

// Bluetooth on the ESP32 / ESP32-S3 can only use the chip's internal RAM — it can
// never be placed in PSRAM. On a tight build, once the WiFi AP is up there can be
// too little internal RAM left, and NimBLEDevice::init() aborts the whole chip when
// the controller can't get its memory. That shows up as an endless boot loop
// (issue #17 on a Seeed XIAO ESP32-S3, issue #18 on a classic ESP32-WROOM-32).
//
// bleInitSafe() checks there is enough free internal RAM before starting Bluetooth —
// both the total free and the largest single free block, because the controller
// needs a contiguous chunk and total-free alone can look fine while fragmentation
// still makes the allocation fail — and it skips Bluetooth instead of crashing when
// it is too tight. WiFi and the dashboard keep running either way. It prints the
// real numbers to serial every time, so a log from any board tells us exactly how
// much room it had and we can tune these limits from real figures instead of
// guessing per chip.
//
// PSRAM boards keep their big buffers in PSRAM, so plenty of internal RAM stays free
// and Bluetooth still starts there. The only boards these limits hold back are the
// non-PSRAM ones that are simply too tight to run Bluetooth without crashing — where
// leaving it off is the correct, safe outcome.
#ifndef BLE_MIN_INTERNAL_HEAP
#define BLE_MIN_INTERNAL_HEAP (64 * 1024)  // total free internal DRAM
#endif
#ifndef BLE_MIN_INTERNAL_BLOCK
#define BLE_MIN_INTERNAL_BLOCK (16 * 1024)  // largest contiguous internal block
#endif

// true  -> Bluetooth is initialized (or already was) and safe to use.
// false -> too little internal RAM to bring it up; the caller must skip, not crash.
inline bool bleInitSafe(const char *name) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (NimBLEDevice::isInitialized())  // NimBLE 2.x (IDF5 / C6)
#else
  if (NimBLEDevice::getInitialized())  // NimBLE 1.4.x
#endif
    return true;
  size_t freeRam = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (freeRam < BLE_MIN_INTERNAL_HEAP || largest < BLE_MIN_INTERNAL_BLOCK) {
    Serial.printf("[BLE] off: internal RAM too low (free=%u largest=%u need=%u/%u)\n",
                  (unsigned)freeRam, (unsigned)largest, (unsigned)BLE_MIN_INTERNAL_HEAP,
                  (unsigned)BLE_MIN_INTERNAL_BLOCK);
    return false;
  }
  Serial.printf("[BLE] init (internal RAM free=%u largest=%u)\n", (unsigned)freeRam,
                (unsigned)largest);
  NimBLEDevice::init(name);
  return true;
}
