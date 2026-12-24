#pragma once
#include <Arduino.h>  // String

// RFID read / clone tool driving a PN532 NFC controller over I2C (13.56 MHz
// ISO14443A / MIFARE Classic). Compiled as its own translation unit (ADR-009);
// implementation in rfid_clone.cpp, wire protocol in pn532_proto.h.
//
// Requires an external PN532 module wired to I2C (default SDA 21, SCL 22). With
// no reader attached, start() still succeeds but the status reports detected=0
// — it never pretends to have hardware it cannot see.
bool rfid_start(const String &q);
void rfid_stop();
void rfid_routes();
