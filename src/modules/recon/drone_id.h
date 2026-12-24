#pragma once
#include <Arduino.h>  // String
#include <stdint.h>

// Drone Remote ID detector (passive). Decodes Open Drone ID (ASTM F3411 /
// ASD-STAN prEN 4709-002) broadcasts carried in Wi-Fi beacons and BLE
// advertisements, inventorying nearby drones and their operators. Listen-only.
// Compiled as its own translation unit (ADR-009); the pure message decoder
// lives in odid_parse.h so the native tests can exercise it without a radio.
//
// di_wifi_ingest() is fed the vendor-specific (221) IE payload by the
// promiscuous sniffer; di_ble_ingest() is fed the 0xFFFA service data by the
// Aegis BLE callback. di_loop() ages the inventory; di_routes() serves the API.
void di_wifi_ingest(const uint8_t *ie_data, uint8_t ie_len, int8_t rssi);
void di_ble_ingest(const uint8_t *svc_data, uint16_t len, int rssi, const char *addr);
void di_loop();
void di_routes();
