#pragma once
// odid_parse.h — Open Drone ID (ASTM F3411 / ASD-STAN prEN 4709-002) message
// decoder. Pure and Arduino-free on purpose: this header is #included directly
// by the native unit tests (test/test_drone_id) so the parser's behaviour is
// proven against synthetic frames without any radio hardware.
//
// Byte offsets follow the OpenDroneID reference "*_encoded" packed layout
// (libopendroneid/opendroneid.h). The message type and the nibble-packed
// fields are extracted with explicit shifts and masks rather than C bitfields,
// whose bit order is implementation-defined. Every read is bounds-checked
// against the caller-supplied length; there is no dynamic allocation and no
// platform dependency.
#include <stdint.h>
#include <string.h>

#define ODID_MSG_SIZE 25  // every Open Drone ID message is exactly 25 bytes
#define ODID_ID_LEN 20    // UAS ID and Operator ID fields are 20 bytes

// Message types (high nibble of byte 0).
enum OdidMsgType {
  ODID_T_BASIC_ID = 0,
  ODID_T_LOCATION = 1,
  ODID_T_AUTH = 2,
  ODID_T_SELF_ID = 3,
  ODID_T_SYSTEM = 4,
  ODID_T_OPERATOR_ID = 5,
  ODID_T_PACK = 0xF,
};

// Accumulated decode of one or more messages belonging to the same broadcast.
struct OdidInfo {
  bool has_basic_id;
  bool has_location;
  bool has_operator_id;
  bool has_system;
  uint8_t id_type;                    // Basic ID: high nibble of byte 1
  uint8_t ua_type;                    // Basic ID: low nibble of byte 1 (0..15)
  char uas_id[ODID_ID_LEN + 1];       // Basic ID serial/registration (NUL-term)
  char operator_id[ODID_ID_LEN + 1];  // Operator ID (NUL-term)
  double lat, lon;                    // aircraft position, degrees (0 if unknown)
  double op_lat, op_lon;              // System message operator location, degrees
  float height_m;                     // height above takeoff, metres
  float speed_mps;                    // horizontal speed, m/s
  uint8_t status;                     // Location status nibble (0..15)
  uint16_t msgs_seen;                 // messages decoded into this struct
};

static inline int32_t odid_rd_i32(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
                   ((uint32_t)p[3] << 24));
}

static inline uint16_t odid_rd_u16(const uint8_t *p) {
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

// Copy up to n bytes of a fixed-width ID field into a C string, keeping only
// printable ASCII and trimming trailing padding spaces.
static inline void odid_copy_id(char *dst, const uint8_t *src, int n) {
  int w = 0;
  for (int i = 0; i < n; i++) {
    char c = (char)src[i];
    if (c == 0)
      break;
    if (c >= 32 && c < 127)
      dst[w++] = c;
  }
  while (w > 0 && dst[w - 1] == ' ')
    w--;
  dst[w] = 0;
}

static inline bool odid_latlon_ok(double lat, double lon, int32_t rlat, int32_t rlon) {
  return (rlat != 0 || rlon != 0) && lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0;
}

// Decode a single 25-byte message, accumulating into o. The caller must ensure
// 25 bytes are readable at m. Returns the message type nibble.
static inline uint8_t odid_decode_one(const uint8_t *m, OdidInfo *o) {
  uint8_t t = (uint8_t)(m[0] >> 4);
  switch (t) {
    case ODID_T_BASIC_ID:
      o->has_basic_id = true;
      o->id_type = (uint8_t)(m[1] >> 4);
      o->ua_type = (uint8_t)(m[1] & 0x0F);
      odid_copy_id(o->uas_id, m + 2, ODID_ID_LEN);
      break;
    case ODID_T_LOCATION: {
      o->has_location = true;
      o->status = (uint8_t)(m[1] >> 4);
      uint8_t speed_mult = (uint8_t)(m[1] & 0x01);
      uint8_t sh = m[3];
      // SpeedHorizontal: 0.25 m/s steps, or 0.75 m/s steps past 63.75 m/s.
      o->speed_mps = speed_mult ? (sh * 0.75f + 255 * 0.25f) : (sh * 0.25f);
      int32_t rlat = odid_rd_i32(m + 5);
      int32_t rlon = odid_rd_i32(m + 9);
      double dlat = rlat * 1e-7, dlon = rlon * 1e-7;
      if (odid_latlon_ok(dlat, dlon, rlat, rlon)) {
        o->lat = dlat;
        o->lon = dlon;
      }
      // Height above takeoff: 0.5 m steps, -1000 m offset (-1000 = unknown).
      o->height_m = odid_rd_u16(m + 17) * 0.5f - 1000.0f;
      break;
    }
    case ODID_T_OPERATOR_ID:
      o->has_operator_id = true;
      odid_copy_id(o->operator_id, m + 2, ODID_ID_LEN);
      break;
    case ODID_T_SYSTEM: {
      o->has_system = true;
      int32_t rlat = odid_rd_i32(m + 2);
      int32_t rlon = odid_rd_i32(m + 6);
      double dlat = rlat * 1e-7, dlon = rlon * 1e-7;
      if (odid_latlon_ok(dlat, dlon, rlat, rlon)) {
        o->op_lat = dlat;
        o->op_lon = dlon;
      }
      break;
    }
    default:
      break;
  }
  o->msgs_seen++;
  return t;
}

// Decode an Open Drone ID payload: either a single 25-byte message or a Message
// Pack (type 0xF: byte1 = per-message size, byte2 = message count, messages
// follow from byte 3). Clears o first. Returns the number of messages decoded,
// 0 if the payload is too short or malformed.
static inline int odid_decode(const uint8_t *buf, uint16_t len, OdidInfo *o) {
  memset(o, 0, sizeof(*o));
  if (!buf || len < 1)
    return 0;
  uint8_t t0 = (uint8_t)(buf[0] >> 4);
  if (t0 == ODID_T_PACK) {
    if (len < 3)
      return 0;
    uint8_t single = buf[1];  // SingleMessageSize, must be 25
    uint8_t count = buf[2];   // MsgPackSize
    if (single != ODID_MSG_SIZE)
      return 0;
    int decoded = 0;
    for (uint8_t i = 0; i < count; i++) {
      uint32_t off = 3u + (uint32_t)i * ODID_MSG_SIZE;
      if (off + ODID_MSG_SIZE > len)
        break;
      odid_decode_one(buf + off, o);
      decoded++;
    }
    return decoded;
  }
  if (len < ODID_MSG_SIZE)
    return 0;
  odid_decode_one(buf, o);
  return 1;
}
