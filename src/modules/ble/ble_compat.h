#pragma once
#include <NimBLEDevice.h>

// ── NimBLE version shim ───────────────────────────────────────────────────────
// The IDF4 boards build against NimBLE-Arduino 1.4.x (Arduino core 2.x). The
// ESP32-C6 builds against NimBLE-Arduino 2.x (Arduino core 3.x / IDF5), whose
// advertising, scan-callback and address APIs differ. Every version-specific
// call lives here so the modules themselves read the same on every board.
//
// Discriminator: Arduino core major version. Core 2.x ships NimBLE 1.4.x in our
// pins; core 3.x ships NimBLE 2.x. This matches the LEDC/mbedTLS guards elsewhere.

#if ESP_ARDUINO_VERSION_MAJOR >= 3
#define PH_SCAN_CB_BASE NimBLEScanCallbacks
#define PH_ADV_CONST const
#else
#define PH_SCAN_CB_BASE NimBLEAdvertisedDeviceCallbacks
#define PH_ADV_CONST
#endif

// Install a scan-callback object (its base class is PH_SCAN_CB_BASE either way).
static inline void phBleSetScanCallbacks(NimBLEScan *s, PH_SCAN_CB_BASE *cb) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  s->setScanCallbacks(cb);
#else
  s->setAdvertisedDeviceCallbacks(cb, false);
#endif
}

// Continuous scan (duration 0 == forever).
static inline void phBleScanForever(NimBLEScan *s) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  s->start(0, false);
#else
  s->start(0, nullptr, false);
#endif
}

// Fixed-duration scan. NimBLE 2.x counts milliseconds; 1.x counts seconds.
static inline void phBleScanFor(NimBLEScan *s, uint32_t seconds) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  s->start(seconds * 1000, false);
#else
  s->start(seconds, false);
#endif
}

// Append a raw advertising payload. 2.x dropped the std::string overload in
// favour of a (uint8_t*, len) one.
static inline void phBleAddData(NimBLEAdvertisementData &d, const uint8_t *p, size_t n) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  d.addData(p, n);
#else
  d.addData(std::string((const char *)p, n));
#endif
}

// Raw 6-byte address bytes. 1.x exposes getNative(); 2.x exposes getVal().
static inline const uint8_t *phBleAddrBytes(const NimBLEAddress &a) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  return a.getVal();
#else
  return a.getNative();
#endif
}
