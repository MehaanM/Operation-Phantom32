#pragma once
// ir_proto.h — Infrared remote protocol encoders, kept pure and Arduino-free so
// the mark/space timing generation is exercised directly by the native tests
// (test/test_ir). The carrier modulation (38 kHz) and GPIO transport live in
// ir_blaster.cpp. Each encoder fills a uint16_t array of durations in
// microseconds, alternating mark (carrier on) then space (carrier off), always
// starting with a mark.
#include <stdint.h>

enum IrProto { IR_NEC = 0, IR_SIRC = 1 };

// NEC: 9 ms header mark + 4.5 ms space, then 32 bits sent LSB-first as
// {addr, ~addr, cmd, ~cmd}; each bit is a 560 us mark then a 560 us space (0) or
// a 1690 us space (1); a final 560 us stop mark. Returns element count.
static inline int ir_encode_nec(uint8_t addr, uint8_t cmd, uint16_t *out, int maxlen) {
  if (maxlen < 2 + 32 * 2 + 1)
    return 0;
  int n = 0;
  out[n++] = 9000;
  out[n++] = 4500;
  uint32_t frame = (uint32_t)addr | ((uint32_t)(uint8_t)~addr << 8) | ((uint32_t)cmd << 16) |
                   ((uint32_t)(uint8_t)~cmd << 24);
  for (int i = 0; i < 32; i++) {
    out[n++] = 560;
    out[n++] = (frame & 1u) ? 1690 : 560;
    frame >>= 1;
  }
  out[n++] = 560;  // stop mark
  return n;
}

// Sony SIRC 12-bit: 2.4 ms header mark + 0.6 ms space, then 7 command bits and
// 5 address bits LSB-first; each bit is a 1.2 ms (1) or 0.6 ms (0) mark followed
// by a 0.6 ms space. Returns element count.
static inline int ir_encode_sirc(uint8_t cmd7, uint8_t addr5, uint16_t *out, int maxlen) {
  if (maxlen < 2 + 12 * 2)
    return 0;
  int n = 0;
  out[n++] = 2400;
  out[n++] = 600;
  uint16_t frame = (uint16_t)(cmd7 & 0x7F) | ((uint16_t)(addr5 & 0x1F) << 7);
  for (int i = 0; i < 12; i++) {
    out[n++] = (frame & 1u) ? 1200 : 600;
    out[n++] = 600;
    frame >>= 1;
  }
  return n;
}

// A TV power code: protocol plus its two parameters (NEC addr/cmd, SIRC
// cmd/addr).
struct IrCode {
  uint8_t proto;
  uint8_t a;
  uint8_t b;
};

// Representative "power" codes spanning common TV remote families. NEC covers
// the bulk of TVs (LG, many generic sets); Sony sets use SIRC. The learn/replay
// path captures a specific remote's exact code when a brand is not covered here.
static const IrCode IR_TV_POWER[] = {
    {IR_NEC, 0x04, 0x08},  // LG / generic NEC power
    {IR_NEC, 0x04, 0x02},  //
    {IR_NEC, 0x00, 0x0C},  //
    {IR_NEC, 0x40, 0x0C},  //
    {IR_NEC, 0x08, 0x08},  //
    {IR_NEC, 0x02, 0x40},  //
    {IR_NEC, 0x10, 0x12},  //
    {IR_NEC, 0x20, 0x10},  //
    {IR_NEC, 0x01, 0xA8},  //
    {IR_NEC, 0x48, 0x15},  //
    {IR_NEC, 0x86, 0x19},  // Hisense-style
    {IR_NEC, 0xFB, 0x04},  //
    {IR_SIRC, 21, 1},      // Sony TV power (cmd 21, device 1)
    {IR_SIRC, 21, 2},      //
    {IR_SIRC, 165, 1},     //
};

#define IR_TV_POWER_COUNT ((int)(sizeof(IR_TV_POWER) / sizeof(IR_TV_POWER[0])))

// Encode one code-DB entry into out. Returns element count, 0 on overflow.
static inline int ir_encode_entry(const IrCode *c, uint16_t *out, int maxlen) {
  if (c->proto == IR_SIRC)
    return ir_encode_sirc(c->a, c->b, out, maxlen);
  return ir_encode_nec(c->a, c->b, out, maxlen);
}
