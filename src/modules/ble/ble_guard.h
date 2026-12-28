#pragma once
#include <NimBLEDevice.h>
#include <esp_heap_caps.h>

// The ESP32 / ESP32-S3 BLE controller and the NimBLE host allocate from INTERNAL
// DRAM — they cannot be placed in PSRAM. On the fullest builds, WiFi AP plus the
// app can leave too little internal RAM free, and NimBLEDevice::init() aborts the
// whole device on a failed controller allocation. The user sees an endless boot
// loop (issue #17, Seeed XIAO ESP32-S3: "BLE_INIT: Malloc failed").
//
// bleInitSafe() gates every BLE bring-up on there being enough free internal DRAM
// and skips it gracefully when there isn't, so WiFi and the dashboard keep running
// instead of the board resetting forever. The threshold sits above the
// controller's init footprint with headroom; a healthy PSRAM board keeps its big
// buffers in PSRAM and has far more than this free, so BLE still comes up there.
#ifndef BLE_MIN_INTERNAL_HEAP
#define BLE_MIN_INTERNAL_HEAP (48 * 1024)
#endif

// true  -> BLE is initialized and safe to use.
// false -> not enough internal DRAM to bring it up; the caller must skip, not crash.
inline bool bleInitSafe(const char *name) {
  if (NimBLEDevice::getInitialized())
    return true;
  if (heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < BLE_MIN_INTERNAL_HEAP)
    return false;
  NimBLEDevice::init(name);
  return true;
}
