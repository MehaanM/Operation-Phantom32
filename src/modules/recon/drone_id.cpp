// drone_id.cpp — Open Drone ID detector (ADR-009 translation unit). Keeps a
// small inventory of nearby drones decoded from Wi-Fi beacon and BLE Remote ID
// broadcasts. All message decoding is delegated to odid_parse.h; this file owns
// the transport framing, the inventory state, and the HTTP API.
#include "drone_id.h"
#include <WebServer.h>
#include <stdlib.h>
#include <string.h>
#include "auth_manager.h"  // auth_check, auth_check_post, auth_reject
#include "odid_parse.h"

extern WebServer server;

// ASD-STAN / Open Drone ID Wi-Fi Beacon vendor-specific element: OUI FA-0B-BC,
// vendor type 0x0D. BLE legacy advertising uses service UUID 0xFFFA with the
// same 0x0D application code as the first service-data byte.
static const uint8_t ODID_WIFI_OUI[3] = {0xFA, 0x0B, 0xBC};
static const uint8_t ODID_APP_CODE = 0x0D;

#define DI_MAX 12          // tracked drones
#define DI_TTL_MS 60000UL  // drop a drone after 60 s of silence

struct DiDrone {
  bool used;
  char id[ODID_ID_LEN + 1];
  char op[ODID_ID_LEN + 1];
  char addr[18];
  double lat, lon;
  double op_lat, op_lon;
  float height, speed;
  int rssi;
  uint8_t ua_type;
  uint8_t src;  // 1 = BLE, 2 = Wi-Fi
  uint32_t last;
};

// The inventory is heap-allocated on first detection so boards that never see a
// drone pay no RAM for it — important on the internal-DRAM-constrained LITE
// boards. Lives for the session once allocated.
static DiDrone *g_di = nullptr;
static uint32_t g_di_total = 0;  // total Remote ID broadcasts decoded

static bool di_ensure() {
  if (!g_di)
    g_di = (DiDrone *)calloc(DI_MAX, sizeof(DiDrone));
  return g_di != nullptr;
}

// Locate the slot for a drone, keyed by UAS ID when known, otherwise by BLE
// address. Reuses an existing slot, a free slot, or evicts the oldest.
static DiDrone *di_slot(const char *id, const char *addr) {
  int free_i = -1, old_i = 0;
  uint32_t oldest = ~0UL;
  bool has_id = id && id[0];
  for (int i = 0; i < DI_MAX; i++) {
    if (g_di[i].used) {
      if (has_id && strncmp(g_di[i].id, id, ODID_ID_LEN) == 0)
        return &g_di[i];
      if (!has_id && addr && strncmp(g_di[i].addr, addr, 17) == 0)
        return &g_di[i];
      if (g_di[i].last < oldest) {
        oldest = g_di[i].last;
        old_i = i;
      }
    } else if (free_i < 0) {
      free_i = i;
    }
  }
  int i = (free_i >= 0) ? free_i : old_i;
  memset(&g_di[i], 0, sizeof(DiDrone));
  g_di[i].used = true;
  return &g_di[i];
}

static void di_store(const OdidInfo &o, int rssi, const char *addr, uint8_t src) {
  if (!di_ensure())
    return;
  g_di_total++;
  DiDrone *d = di_slot(o.has_basic_id ? o.uas_id : "", addr);
  if (o.has_basic_id) {
    strncpy(d->id, o.uas_id, ODID_ID_LEN);
    d->ua_type = o.ua_type;
  }
  if (o.has_operator_id)
    strncpy(d->op, o.operator_id, ODID_ID_LEN);
  if (o.has_location) {
    if (o.lat != 0.0 || o.lon != 0.0) {
      d->lat = o.lat;
      d->lon = o.lon;
    }
    d->height = o.height_m;
    d->speed = o.speed_mps;
  }
  if (o.has_system && (o.op_lat != 0.0 || o.op_lon != 0.0)) {
    d->op_lat = o.op_lat;
    d->op_lon = o.op_lon;
  }
  if (addr)
    strncpy(d->addr, addr, 17);
  d->rssi = rssi;
  d->src = src;
  d->last = millis();
}

void di_wifi_ingest(const uint8_t *ie_data, uint8_t ie_len, int8_t rssi) {
  if (!ie_data || ie_len < 6)
    return;
  if (memcmp(ie_data, ODID_WIFI_OUI, 3) != 0 || ie_data[3] != ODID_APP_CODE)
    return;
  // Beacon layout is OUI(3) + type(1) + msg-counter(1) + message pack. Try the
  // counted layout first, then the uncounted one, so a slightly different
  // encoder still parses.
  OdidInfo o;
  if (odid_decode(ie_data + 5, (uint16_t)(ie_len - 5), &o) > 0 ||
      odid_decode(ie_data + 4, (uint16_t)(ie_len - 4), &o) > 0)
    di_store(o, rssi, nullptr, 2);
}

void di_ble_ingest(const uint8_t *svc_data, uint16_t len, int rssi, const char *addr) {
  if (!svc_data || len < 3 || svc_data[0] != ODID_APP_CODE)
    return;
  // Service data is app-code(1) + msg-counter(1) + message (single or pack).
  OdidInfo o;
  if (odid_decode(svc_data + 2, (uint16_t)(len - 2), &o) > 0)
    di_store(o, rssi, addr, 1);
}

void di_loop() {
  if (!g_di)
    return;
  uint32_t now = millis();
  for (int i = 0; i < DI_MAX; i++)
    if (g_di[i].used && (now - g_di[i].last) > DI_TTL_MS)
      g_di[i].used = false;
}

static String di_esc(const char *s) {
  String o;
  for (const char *p = s; p && *p; p++) {
    char c = *p;
    if (c == '"' || c == '\\')
      o += '\\';
    o += c;
  }
  return o;
}

void di_routes() {
  server.on("/api/droneid/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    uint32_t now = millis();
    int count = 0;
    String arr = "[";
    char line[240];
    for (int i = 0; g_di && i < DI_MAX; i++) {
      if (!g_di[i].used)
        continue;
      snprintf(
          line, sizeof(line),
          "%s{\"id\":\"%s\",\"op\":\"%s\",\"lat\":%.6f,\"lon\":%.6f,\"op_lat\":%.6f,"
          "\"op_lon\":%.6f,\"height\":%.1f,\"speed\":%.1f,\"rssi\":%d,\"ua\":%u,\"src\":\"%s\","
          "\"age\":%lu}",
          count ? "," : "", di_esc(g_di[i].id).c_str(), di_esc(g_di[i].op).c_str(), g_di[i].lat,
          g_di[i].lon, g_di[i].op_lat, g_di[i].op_lon, (double)g_di[i].height,
          (double)g_di[i].speed, g_di[i].rssi, (unsigned)g_di[i].ua_type,
          g_di[i].src == 1 ? "ble" : "wifi", (unsigned long)((now - g_di[i].last) / 1000));
      arr += line;
      count++;
    }
    arr += "]";
    char head[48];
    snprintf(head, sizeof(head),
             "{\"total\":%lu,\"count\":%d,\"drones\":", (unsigned long)g_di_total, count);
    server.send(200, "application/json", String(head) + arr + "}");
  });

  server.on("/api/droneid/clear", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    for (int i = 0; g_di && i < DI_MAX; i++)
      g_di[i].used = false;
    g_di_total = 0;
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
