#pragma once
#include <esp_wifi.h>

// radio_tx.h — the single enforced radio-transmit entry point (device build).
//
// esp_wifi_80211_tx() on its own bypasses the central rate limiter. The limiter
// in rate_limiter_adv.h installs itself with a macro that rewrites
// esp_wifi_80211_tx -> rla_global_tx, but a macro only reaches the translation
// unit that includes that header (effectively just main.cpp and the headers it
// pulls in). A separate .cpp module compiles on its own, never sees the macro,
// and would transmit completely unmetered.
//
// So every module calls phantom_safe_tx() instead of esp_wifi_80211_tx()
// directly. It is defined once, in main.cpp's translation unit where the limiter
// state actually lives, and routes the frame through the per-tool and global
// token buckets (keyed on the currently active tool) before it reaches the radio.
// This gives one enforcement boundary that no module can go around, and the build
// guards it with a grep check that rejects raw esp_wifi_80211_tx() calls in any
// .cpp file (see .github/workflows/build.yml).
//
// Native unit tests use a separate shim (test/native_hal/radio_tx.h) that
// forwards to the mocked esp_wifi_80211_tx, since the native build has no radio
// and no limiter.
esp_err_t phantom_safe_tx(wifi_interface_t ifx, const void *buffer, int len, bool en_sys_seq);
