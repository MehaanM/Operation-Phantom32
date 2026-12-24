// rfid_clone.cpp — PN532 RFID read / clone tool (ADR-009 translation unit).
// Reads ISO14443A card UIDs, dumps MIFARE Classic sectors with the default key,
// and writes a stored dump back to a writable (magic) card to duplicate it.
// Wire protocol and checksums live in pn532_proto.h; this file owns the I2C
// transport, the card workflow, the state and the HTTP API.
#include "rfid_clone.h"
#include <Wire.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "auth_manager.h"  // auth_check, auth_check_post, auth_reject
#include "module.h"        // tool_start, tool_stop, WebServer
#include "pn532_proto.h"

extern WebServer server;

static bool rfid_running = false;
static TaskHandle_t rfid_task = nullptr;
static bool rfid_detected = false;
static int rfid_sda = 21;
static int rfid_scl = 22;
static char rfid_mode[8] = "scan";

// Last read card.
static char rfid_uid_hex[21] = "";
static uint8_t rfid_uid[10];
static uint8_t rfid_uid_len = 0;
static uint8_t rfid_sak = 0;
static uint16_t rfid_atqa = 0;

// Dump buffer (sectors 0-3 of a MIFARE Classic 1K).
#define RFID_DUMP_BLOCKS 16
static uint8_t rfid_dump[RFID_DUMP_BLOCKS][16];
static int rfid_dump_count = 0;
static uint32_t rfid_writes = 0;
static char rfid_status[48] = "idle";

static const uint8_t MIFARE_DEFAULT_KEY[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// ── PN532 I2C transport ──────────────────────────────────────────────────────
static bool pn532_i2c_ready() {
  if (Wire.requestFrom((uint8_t)PN532_I2C_ADDRESS, (uint8_t)1) < 1)
    return false;
  return (Wire.read() & 0x01) == 0x01;
}

static bool pn532_wait_ready(uint32_t to_ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < to_ms) {
    if (pn532_i2c_ready())
      return true;
    delay(2);
  }
  return false;
}

static int pn532_i2c_read_frame(uint8_t *buf, uint8_t n) {
  uint8_t got = Wire.requestFrom((uint8_t)PN532_I2C_ADDRESS, (uint8_t)(n + 1));
  if (got < 1)
    return -1;
  Wire.read();  // leading ready-status byte
  int i = 0;
  while (Wire.available() && i < n)
    buf[i++] = Wire.read();
  return i;
}

static bool pn532_send(const uint8_t *data, uint8_t dlen) {
  uint8_t fr[48];
  if ((int)dlen + 8 > (int)sizeof(fr))
    return false;
  uint8_t fl = pn532_build_frame(fr, data, dlen);
  Wire.beginTransmission((uint8_t)PN532_I2C_ADDRESS);
  Wire.write(fr, fl);
  return Wire.endTransmission() == 0;
}

static bool pn532_recv_ack() {
  if (!pn532_wait_ready(50))
    return false;
  uint8_t b[8];
  int n = pn532_i2c_read_frame(b, 6);
  return n >= 6 && pn532_is_ack(b, (uint8_t)n);
}

// Send a command and copy the response payload (after the TFI) into resp.
// Returns payload length, or -1 on any failure.
static int pn532_cmd(const uint8_t *data, uint8_t dlen, uint8_t *resp, uint8_t rmax,
                     uint32_t to_ms) {
  if (!pn532_send(data, dlen))
    return -1;
  if (!pn532_recv_ack())
    return -1;
  if (!pn532_wait_ready(to_ms))
    return -1;
  uint8_t raw[72];
  int n = pn532_i2c_read_frame(raw, (uint8_t)(sizeof(raw) - 1));
  if (n <= 0)
    return -1;
  const uint8_t *pd = nullptr;
  uint8_t pl = 0;
  if (!pn532_parse_response(raw, (uint8_t)n, &pd, &pl))
    return -1;
  uint8_t c = pl < rmax ? pl : rmax;
  memcpy(resp, pd, c);
  return c;
}

static bool pn532_firmware() {
  uint8_t cmd[1] = {PN532_CMD_GETFIRMWAREVERSION};
  uint8_t r[16];
  int n = pn532_cmd(cmd, 1, r, sizeof(r), 100);
  return n >= 5 && r[0] == 0x03;  // response code for GetFirmwareVersion
}

static bool pn532_samconfig() {
  uint8_t cmd[4] = {PN532_CMD_SAMCONFIGURATION, 0x01, 0x14, 0x01};
  uint8_t r[8];
  int n = pn532_cmd(cmd, 4, r, sizeof(r), 100);
  return n >= 1 && r[0] == 0x15;
}

// ── Card operations ──────────────────────────────────────────────────────────
static int pn532_read_uid(uint8_t *uid, uint8_t *sak, uint16_t *atqa) {
  uint8_t cmd[3] = {PN532_CMD_INLISTPASSIVETARGET, 0x01, 0x00};  // 1 target, 106 kbps type A
  uint8_t r[32];
  int n = pn532_cmd(cmd, 3, r, sizeof(r), 200);
  if (n < 7 || r[0] != 0x4B || r[1] < 1)
    return 0;
  if (atqa)
    *atqa = (uint16_t)((r[3] << 8) | r[4]);
  if (sak)
    *sak = r[5];
  uint8_t idlen = r[6];
  if (idlen > 10)
    idlen = 10;
  if ((int)(7 + idlen) > n)
    return 0;
  memcpy(uid, r + 7, idlen);
  return idlen;
}

static bool pn532_mifare_auth(uint8_t block, const uint8_t *uid, uint8_t uidlen) {
  uint8_t cmd[4 + 6 + 10];
  uint8_t i = 0;
  cmd[i++] = PN532_CMD_INDATAEXCHANGE;
  cmd[i++] = 0x01;  // target 1
  cmd[i++] = MIFARE_AUTH_A;
  cmd[i++] = block;
  memcpy(cmd + i, MIFARE_DEFAULT_KEY, 6);
  i += 6;
  memcpy(cmd + i, uid, uidlen);
  i += uidlen;
  uint8_t r[8];
  int n = pn532_cmd(cmd, i, r, sizeof(r), 150);
  return n >= 2 && r[0] == 0x41 && r[1] == 0x00;  // InDataExchange status 0 = ok
}

static bool pn532_mifare_read(uint8_t block, uint8_t *out16) {
  uint8_t cmd[4] = {PN532_CMD_INDATAEXCHANGE, 0x01, MIFARE_CMD_READ, block};
  uint8_t r[24];
  int n = pn532_cmd(cmd, 4, r, sizeof(r), 150);
  if (n < 18 || r[0] != 0x41 || r[1] != 0x00)
    return false;
  memcpy(out16, r + 2, 16);
  return true;
}

static bool pn532_mifare_write(uint8_t block, const uint8_t *in16) {
  uint8_t cmd[4 + 16];
  cmd[0] = PN532_CMD_INDATAEXCHANGE;
  cmd[1] = 0x01;
  cmd[2] = MIFARE_CMD_WRITE;
  cmd[3] = block;
  memcpy(cmd + 4, in16, 16);
  uint8_t r[8];
  int n = pn532_cmd(cmd, 20, r, sizeof(r), 150);
  return n >= 2 && r[0] == 0x41 && r[1] == 0x00;
}

static void rfid_capture_uid() {
  uint8_t uid[10], sak = 0;
  uint16_t atqa = 0;
  int len = pn532_read_uid(uid, &sak, &atqa);
  if (len > 0) {
    memcpy(rfid_uid, uid, len);
    rfid_uid_len = (uint8_t)len;
    rfid_sak = sak;
    rfid_atqa = atqa;
    pn532_uid_hex(rfid_uid_hex, uid, (uint8_t)len);
    snprintf(rfid_status, sizeof(rfid_status), "card %s", rfid_uid_hex);
  }
}

static void rfid_do_dump() {
  if (rfid_uid_len == 0) {
    rfid_capture_uid();
    if (rfid_uid_len == 0) {
      snprintf(rfid_status, sizeof(rfid_status), "no card");
      return;
    }
  }
  rfid_dump_count = 0;
  for (int blk = 0; blk < RFID_DUMP_BLOCKS; blk++) {
    if (blk % 4 == 0 && !pn532_mifare_auth((uint8_t)blk, rfid_uid, rfid_uid_len))
      break;  // sector auth failed (non-default key)
    if (!pn532_mifare_read((uint8_t)blk, rfid_dump[blk]))
      break;
    rfid_dump_count = blk + 1;
  }
  snprintf(rfid_status, sizeof(rfid_status), "dumped %d blocks", rfid_dump_count);
}

static void rfid_do_clone() {
  if (rfid_dump_count == 0) {
    snprintf(rfid_status, sizeof(rfid_status), "dump first");
    return;
  }
  uint8_t uid[10];
  uint8_t len = pn532_read_uid(uid, nullptr, nullptr);
  if (len == 0) {
    snprintf(rfid_status, sizeof(rfid_status), "no target card");
    return;
  }
  int written = 0;
  for (int blk = 0; blk < rfid_dump_count; blk++) {
    if (blk == 0)
      continue;  // manufacturer block: only magic cards accept a block-0 write
    if ((blk + 1) % 4 == 0)
      continue;  // skip sector trailers (keys/access bits)
    if (blk % 4 == 0 && !pn532_mifare_auth((uint8_t)blk, uid, len))
      break;
    if (pn532_mifare_write((uint8_t)blk, rfid_dump[blk]))
      written++;
  }
  rfid_writes += written;
  snprintf(rfid_status, sizeof(rfid_status), "wrote %d blocks", written);
}

static void rfid_run(void *) {
  rfid_detected = false;
  Wire.begin(rfid_sda, rfid_scl);
  delay(10);
  if (!pn532_firmware() || !pn532_samconfig()) {
    snprintf(rfid_status, sizeof(rfid_status), "PN532 not detected");
    Serial.println("[rfid] PN532 not detected on I2C");
    rfid_running = false;
    rfid_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  rfid_detected = true;

  if (strcmp(rfid_mode, "dump") == 0) {
    rfid_do_dump();
  } else if (strcmp(rfid_mode, "clone") == 0) {
    rfid_do_clone();
  }

  // Scan mode (and after a one-shot action) continuously polls for cards.
  while (rfid_running) {
    if (strcmp(rfid_mode, "scan") == 0)
      rfid_capture_uid();
    vTaskDelay(pdMS_TO_TICKS(300));
  }
  rfid_task = nullptr;
  vTaskDelete(nullptr);
}

bool rfid_start(const String &q) {
  if (rfid_running)
    return false;
  int i;
  if ((i = q.indexOf("sda=")) >= 0)
    rfid_sda = q.substring(i + 4).toInt();
  if ((i = q.indexOf("scl=")) >= 0)
    rfid_scl = q.substring(i + 4).toInt();
  strcpy(rfid_mode, "scan");
  if ((i = q.indexOf("mode=")) >= 0) {
    String m = q.substring(i + 5);
    if (m.startsWith("dump"))
      strcpy(rfid_mode, "dump");
    else if (m.startsWith("clone"))
      strcpy(rfid_mode, "clone");
  }
  rfid_running = true;
  xTaskCreate(rfid_run, "rfid", 4096, nullptr, 5, &rfid_task);
  return true;
}

void rfid_stop() {
  rfid_running = false;
}

void rfid_routes() {
  server.on("/api/rfid/start", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    String q = server.hasArg("plain") ? server.arg("plain") : "";
    bool ok = tool_start("rfid", q);
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });

  server.on("/api/rfid/stop", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    tool_stop("rfid");
    server.send(200, "application/json", "{\"ok\":1}");
  });

  server.on("/api/rfid/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    char j[300];
    snprintf(
        j, sizeof(j),
        "{\"running\":%d,\"detected\":%d,\"mode\":\"%s\",\"uid\":\"%s\",\"sak\":%u,\"atqa\":%u,"
        "\"dump_blocks\":%d,\"writes\":%lu,\"status\":\"%s\"}",
        rfid_running ? 1 : 0, rfid_detected ? 1 : 0, rfid_mode, rfid_uid_hex, (unsigned)rfid_sak,
        (unsigned)rfid_atqa, rfid_dump_count, (unsigned long)rfid_writes, rfid_status);
    server.send(200, "application/json", j);
  });

  server.on("/api/rfid/dump", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    static const char H[] = "0123456789ABCDEF";
    char row[33];
    String j = "{\"blocks\":[";
    for (int b = 0; b < rfid_dump_count; b++) {
      for (int k = 0; k < 16; k++) {
        row[2 * k] = H[rfid_dump[b][k] >> 4];
        row[2 * k + 1] = H[rfid_dump[b][k] & 0x0F];
      }
      row[32] = 0;
      if (b)
        j += ',';
      j += '"';
      j += row;
      j += '"';
    }
    j += "]}";
    server.send(200, "application/json", j);
  });
}
