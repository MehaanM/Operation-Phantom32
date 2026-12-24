#pragma once
#include <Arduino.h>  // String

// Infrared transmitter / learner. Drives an IR LED on a GPIO with a 38 kHz
// carrier (LEDC) to blast TV power-off codes ("TV-B-Gone" style), and captures
// a remote's raw timing from a TSOP-style receiver for exact replay. Compiled
// as its own translation unit (ADR-009); protocol encoders are in ir_proto.h.
//
// Requires an external IR LED on the TX pin (default GPIO 4) and, for learning,
// an IR receiver module on the RX pin (default GPIO 15).
bool ir_start(const String &q);
void ir_stop();
void ir_routes();
