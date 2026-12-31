#pragma once
// radio_tx.h — native-test HAL shim.
//
// On the device, phantom_safe_tx() routes every frame through the central rate
// limiter before the radio (see src/security/radio_tx.h, defined in main.cpp's
// TU). Native tests have no radio and no limiter, so the modules under test
// (test_evil_twin_real, test_deauth_storm_real, test_probe_flood_real) forward
// straight to the mocked esp_wifi_80211_tx in the native HAL.
#include "esp_wifi.h"

inline esp_err_t phantom_safe_tx(wifi_interface_t ifx, const void *buffer, int len,
                                 bool en_sys_seq) {
  return esp_wifi_80211_tx(ifx, buffer, len, en_sys_seq);
}
