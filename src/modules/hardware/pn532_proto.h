#pragma once
// pn532_proto.h — PN532 NFC controller wire protocol (NXP UM0701-02), kept pure
// and Arduino-free so the frame building, checksums, ACK recognition and UID
// formatting are exercised directly by the native tests (test/test_rfid). The
// transport (I2C) and the card logic live in rfid_clone.cpp.
#include <stdint.h>
#include <string.h>

// PN532 normal information frame (host -> controller):
//   00 00 FF LEN LCS TFI(0xD4) PD0..PDn DCS 00
// LEN counts TFI + data; LCS makes (LEN+LCS)&0xFF == 0; DCS makes
// (TFI + sum(PD) + DCS)&0xFF == 0.
#define PN532_HOST_TO_PN532 0xD4
#define PN532_PN532_TO_HOST 0xD5
#define PN532_I2C_ADDRESS 0x24  // 7-bit

// Commands used by the RFID module.
#define PN532_CMD_GETFIRMWAREVERSION 0x02
#define PN532_CMD_SAMCONFIGURATION 0x14
#define PN532_CMD_INLISTPASSIVETARGET 0x4A
#define PN532_CMD_INDATAEXCHANGE 0x40

// MIFARE Classic.
#define MIFARE_AUTH_A 0x60
#define MIFARE_AUTH_B 0x61
#define MIFARE_CMD_READ 0x30
#define MIFARE_CMD_WRITE 0xA0

// Build a command frame into out[] (which must hold dlen + 8 bytes). data is the
// command byte followed by its parameters. Returns the frame length in bytes.
static inline uint8_t pn532_build_frame(uint8_t *out, const uint8_t *data, uint8_t dlen) {
  uint8_t i = 0;
  out[i++] = 0x00;  // preamble
  out[i++] = 0x00;  // start 1
  out[i++] = 0xFF;  // start 2
  uint8_t len = (uint8_t)(dlen + 1);
  out[i++] = len;
  out[i++] = (uint8_t)(0x100 - len);  // LCS
  out[i++] = PN532_HOST_TO_PN532;
  uint8_t sum = PN532_HOST_TO_PN532;
  for (uint8_t k = 0; k < dlen; k++) {
    out[i++] = data[k];
    sum = (uint8_t)(sum + data[k]);
  }
  out[i++] = (uint8_t)(0x100 - sum);  // DCS
  out[i++] = 0x00;                    // postamble
  return i;
}

static inline bool pn532_is_ack(const uint8_t *b, uint8_t n) {
  static const uint8_t ack[6] = {0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00};
  return n >= 6 && memcmp(b, ack, 6) == 0;
}

// Validate a response frame that begins at the 00 00 FF start code. On success
// returns true and points *data/*dlen at the PDn payload (after the TFI). Checks
// the length checksum (LCS), the data checksum (DCS) and that TFI is 0xD5.
static inline bool pn532_parse_response(const uint8_t *b, uint8_t n, const uint8_t **data,
                                        uint8_t *dlen) {
  if (n < 7 || b[0] != 0x00 || b[1] != 0x00 || b[2] != 0xFF)
    return false;
  uint8_t len = b[3];
  uint8_t lcs = b[4];
  if (len == 0 || (uint8_t)(len + lcs) != 0)
    return false;
  if ((uint16_t)(5 + len + 1) > n)
    return false;  // need TFI..PDn (len bytes) + DCS
  if (b[5] != PN532_PN532_TO_HOST)
    return false;
  uint8_t sum = 0;
  for (uint8_t i = 0; i < len; i++)
    sum = (uint8_t)(sum + b[5 + i]);
  uint8_t dcs = b[5 + len];
  if ((uint8_t)(sum + dcs) != 0)
    return false;
  *data = b + 6;               // first PD byte (after TFI)
  *dlen = (uint8_t)(len - 1);  // minus the TFI
  return true;
}

// Format a card UID as uppercase hex. out must hold 2*len + 1 bytes.
static inline void pn532_uid_hex(char *out, const uint8_t *uid, uint8_t len) {
  static const char H[] = "0123456789ABCDEF";
  uint8_t w = 0;
  for (uint8_t i = 0; i < len && i < 10; i++) {
    out[w++] = H[uid[i] >> 4];
    out[w++] = H[uid[i] & 0x0F];
  }
  out[w] = 0;
}
