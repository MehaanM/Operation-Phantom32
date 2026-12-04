#pragma once
// pmksa_tracker.h — PMKSA (PMK Security Association) cache state tracker.
// Monitors EAPOL key exchanges and 802.11r FT protocols to track PMKSA
// lifetimes, detect premature cache expiry, and audit key rotation.
// Prefix: pst_

#include <Arduino.h>

#define PST_MAX_ENTRIES 32
#define PST_LIFETIME_DEFAULT 43200  // 12 hours in seconds

struct PmksaEntry {
  bool active;
  uint8_t ap_bssid[6];
  uint8_t client_mac[6];
  uint8_t pmkid[16];
  bool has_pmkid;
  uint32_t created_at;   // millis()/1000
  uint32_t expires_at;   // 0 = unknown
  uint32_t last_reauth;  // last full 4-way seen
  uint32_t reauth_count;
  bool reauthenticated;  // SA refreshed via PMKSA cache (no password exchange)
  uint8_t akm;           // AKM suite
  bool ft_used;          // Fast Transition used for this entry
};

static struct {
  PmksaEntry entries[PST_MAX_ENTRIES];
  uint8_t count;
  uint32_t total_auths;
  uint32_t cached_auths;   // authentications that reused PMKSA
  uint32_t cache_expires;  // entries that expired
  bool running;
} g_pst = {};

static bool pst_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static PmksaEntry *pst_find(const uint8_t *ap, const uint8_t *client) {
  for (int i = 0; i < PST_MAX_ENTRIES; i++) {
    if (!g_pst.entries[i].active)
      continue;
    if (pst_mac_eq(g_pst.entries[i].ap_bssid, ap) &&
        pst_mac_eq(g_pst.entries[i].client_mac, client))
      return &g_pst.entries[i];
  }
  return nullptr;
}

static PmksaEntry *pst_alloc(const uint8_t *ap, const uint8_t *client) {
  for (int i = 0; i < PST_MAX_ENTRIES; i++) {
    if (!g_pst.entries[i].active) {
      memset(&g_pst.entries[i], 0, sizeof(g_pst.entries[i]));
      g_pst.entries[i].active = true;
      memcpy(g_pst.entries[i].ap_bssid, ap, 6);
      memcpy(g_pst.entries[i].client_mac, client, 6);
      g_pst.count++;
      return &g_pst.entries[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < PST_MAX_ENTRIES; i++)
    if (g_pst.entries[i].created_at < oldest) {
      oldest = g_pst.entries[i].created_at;
      idx = i;
    }
  memset(&g_pst.entries[idx], 0, sizeof(g_pst.entries[0]));
  g_pst.entries[idx].active = true;
  memcpy(g_pst.entries[idx].ap_bssid, ap, 6);
  memcpy(g_pst.entries[idx].client_mac, client, 6);
  return &g_pst.entries[idx];
}

void pst_on_eapol(const uint8_t *ap_bssid, const uint8_t *client_mac, const uint8_t *pmkid,
                  bool has_pmkid, uint8_t akm, bool is_ft, uint32_t now_s) {
  if (!g_pst.running)
    return;
  g_pst.total_auths++;

  PmksaEntry *e = pst_find(ap_bssid, client_mac);

  if (has_pmkid && e) {
    // Check if PMKID matches — this is a cached auth
    if (e->has_pmkid && memcmp(e->pmkid, pmkid, 16) == 0) {
      g_pst.cached_auths++;
      e->reauthenticated = true;
      e->reauth_count++;
      e->last_reauth = now_s;
      return;
    }
  }

  // New or refreshed auth
  if (!e)
    e = pst_alloc(ap_bssid, client_mac);
  if (!e)
    return;

  e->created_at = now_s;
  e->last_reauth = now_s;
  e->expires_at = now_s + PST_LIFETIME_DEFAULT;
  e->akm = akm;
  e->ft_used = is_ft;
  e->reauth_count = 0;
  e->reauthenticated = false;

  if (has_pmkid && pmkid) {
    memcpy(e->pmkid, pmkid, 16);
    e->has_pmkid = true;
  }
}

void pst_check_expiry(uint32_t now_s) {
  for (int i = 0; i < PST_MAX_ENTRIES; i++) {
    PmksaEntry &e = g_pst.entries[i];
    if (!e.active)
      continue;
    if (e.expires_at > 0 && now_s > e.expires_at) {
      e.active = false;
      g_pst.count--;
      g_pst.cache_expires++;
    }
  }
}

static String pst_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static void pst_routes() {
  extern WebServer server;
  server.on("/api/pmksa/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_pst.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmksa/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_pst.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmksa/stats", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    pst_check_expiry(millis() / 1000);
    server.send(200, "application/json",
                "{\"active\":" + String(g_pst.count) + ",\"total_auths\":" +
                    String(g_pst.total_auths) + ",\"cached_auths\":" + String(g_pst.cached_auths) +
                    ",\"expired\":" + String(g_pst.cache_expires) + "}");
  });
  server.on("/api/pmksa/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_pst, 0, sizeof(g_pst));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
