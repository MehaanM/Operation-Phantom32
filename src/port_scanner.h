#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <string.h>
#include <stdint.h>
#include <esp_heap_caps.h>

// ── Port Scanner ──────────────────────────────────────────────────────────────
//
// TCP port scanner for connected clients on the AP subnet.
// Uses non-blocking connect with configurable timeout. Identifies
// common services by port number.

#define PS_MAX_HOSTS 12
#define PS_MAX_PORTS_PER 24
#define PS_CONNECT_TIMEOUT_MS 800

// ── Scan state ────────────────────────────────────────────────────────────────
enum PsScanState : uint8_t {
  PS_SCAN_IDLE = 0,
  PS_SCAN_RUNNING = 1,
  PS_SCAN_DONE = 2,
  PS_SCAN_FAILED = 3,
};

// ── Port result ───────────────────────────────────────────────────────────────
struct PsPortResult {
  uint16_t port;
  bool open;
  uint32_t rtt_ms;
  char banner[48];  // grabbed if open
};

// ── Host result ───────────────────────────────────────────────────────────────
struct PsHostResult {
  char ip[16];
  uint32_t scan_start_ms;
  uint32_t scan_end_ms;
  PsPortResult ports[PS_MAX_PORTS_PER];
  uint8_t port_count;
  uint8_t open_count;
  bool alive;
};

// ── Well-known port table ──────────────────────────────────────────────────────
struct PsWellKnown {
  uint16_t port;
  const char *service;
};

// Port -> service name. Descriptions were dropped to save flash on the tightest
// boards; the service name is what the UI and reports actually show.
static const PsWellKnown PS_WELL_KNOWN[] = {
    {21, "FTP"},          {22, "SSH"},        {23, "Telnet"},  {25, "SMTP"},
    {53, "DNS"},          {80, "HTTP"},       {110, "POP3"},   {135, "MSRPC"},
    {139, "NetBIOS"},     {143, "IMAP"},      {161, "SNMP"},   {443, "HTTPS"},
    {445, "SMB"},         {554, "RTSP"},      {587, "SMTP"},   {623, "IPMI"},
    {631, "IPP"},         {993, "IMAPS"},     {995, "POP3S"},  {1080, "SOCKS"},
    {1433, "MSSQL"},      {1723, "PPTP"},     {1900, "UPnP"},  {2049, "NFS"},
    {2375, "Docker"},     {3000, "HTTP"},     {3306, "MySQL"}, {3389, "RDP"},
    {4444, "Metasploit"}, {4567, "HTTP"},     {5000, "HTTP"},  {5432, "Postgres"},
    {5555, "ADB"},        {5900, "VNC"},      {5985, "WinRM"}, {6379, "Redis"},
    {7070, "HTTP"},       {7547, "TR-069"},   {8080, "HTTP"},  {8443, "HTTPS"},
    {8888, "HTTP"},       {9000, "HTTP"},     {9090, "HTTP"},  {9200, "HTTP"},
    {10000, "Webmin"},    {27017, "MongoDB"}, {0, nullptr}};

static const char *ps_service_name(uint16_t port) {
  for (int i = 0; PS_WELL_KNOWN[i].service; i++) {
    if (PS_WELL_KNOWN[i].port == port)
      return PS_WELL_KNOWN[i].service;
  }
  return nullptr;
}

// ── Default port list ──────────────────────────────────────────────────────────
static const uint16_t PS_DEFAULT_PORTS[] = {
    21,   22,   23,   25,   53,   80,   110,  135,  139,  143,  443,   445,   554,  587,
    631,  993,  995,  1080, 1433, 1723, 1900, 2049, 2375, 3000, 3306,  3389,  4444, 5000,
    5432, 5555, 5900, 5985, 6379, 7547, 8080, 8443, 8888, 9200, 10000, 27017, 0};

static uint16_t ps_default_port_count() {
  uint16_t c = 0;
  while (PS_DEFAULT_PORTS[c])
    c++;
  return c;
}

// ── Scanner state ──────────────────────────────────────────────────────────────
struct PsState {
  PsHostResult *results;  // lazily allocated (PSRAM-preferred); see psc_ensure_results()
  uint8_t result_count;
  PsScanState state;
  char current_ip[16];
  uint8_t current_host_idx;
  uint32_t scan_start_ms;
  uint32_t total_scanned;
  uint32_t total_open;
  char target_ips[PS_MAX_HOSTS][16];
  uint8_t target_count;
  uint16_t task_ports[PS_MAX_PORTS_PER];  // ports queued for the running scan task
  uint8_t task_port_count;
};

// The whole state — target list, scan params, and the ~15 KB results table — is
// heap-allocated on first use rather than held in static DRAM. On the classic
// WROOM even the few hundred bytes of scalars/buffers tip internal RAM over at
// link time, and the results table alone is far too big. Allocation prefers PSRAM
// (heap_caps_malloc returns null without it, so we fall back to the internal
// heap), so on PSRAM boards it costs no internal RAM at all, and on every board
// it costs nothing until the scanner is actually used.
static PsState *g_psp = nullptr;
#define g_ps (*g_psp)

static bool psc_ensure_state() {
  if (g_psp)
    return true;
  g_psp = (PsState *)heap_caps_calloc(1, sizeof(PsState), MALLOC_CAP_SPIRAM);
  if (!g_psp)
    g_psp = (PsState *)calloc(1, sizeof(PsState));
  return g_psp != nullptr;
}

static bool psc_ensure_results() {
  if (!psc_ensure_state())
    return false;
  if (g_ps.results)
    return true;
  size_t sz = sizeof(PsHostResult) * PS_MAX_HOSTS;
  g_ps.results = (PsHostResult *)heap_caps_malloc(sz, MALLOC_CAP_SPIRAM);
  if (!g_ps.results)
    g_ps.results = (PsHostResult *)malloc(sz);
  if (g_ps.results)
    memset(g_ps.results, 0, sz);
  return g_ps.results != nullptr;
}

// Reset scan state and counters without dropping the (possibly PSRAM) results buffer.
static void psc_reset() {
  if (!g_psp)
    return;
  PsHostResult *keep = g_ps.results;
  if (keep)
    memset(keep, 0, sizeof(PsHostResult) * PS_MAX_HOSTS);
  memset(g_psp, 0, sizeof(PsState));
  g_ps.results = keep;
  g_ps.state = PS_SCAN_IDLE;
}

// ── Scan one port (blocking, short timeout) ───────────────────────────────────
static bool ps_scan_port(const char *ip, uint16_t port, uint32_t *rtt_out, char *banner,
                         size_t banner_sz) {
  WiFiClient c;
  uint32_t t0 = millis();
  bool ok = c.connect(ip, port, PS_CONNECT_TIMEOUT_MS);
  uint32_t rtt = millis() - t0;
  if (rtt_out)
    *rtt_out = rtt;
  if (ok) {
    banner[0] = 0;
    // Try quick banner grab for text services
    uint32_t t = millis();
    while (millis() - t < 250 && !c.available())
      delay(5);
    int n = 0;
    while (c.available() && n < (int)banner_sz - 1) {
      char b = c.read();
      if (b == '\r' || b == '\n')
        break;
      if (b >= 0x20)
        banner[n++] = b;
    }
    banner[n] = 0;
    c.stop();
    return true;
  }
  c.stop();
  return false;
}

// ── Scan single host ──────────────────────────────────────────────────────────
static PsHostResult ps_scan_host(const char *ip, const uint16_t *ports, uint8_t port_count) {
  PsHostResult r;
  memset(&r, 0, sizeof(r));
  strncpy(r.ip, ip, 15);
  r.ip[15] = 0;
  r.scan_start_ms = millis();

  // Quick alive check on port 80
  r.alive = false;
  WiFiClient c;
  if (c.connect(ip, 80, 300) || c.connect(ip, 443, 300)) {
    r.alive = true;
    c.stop();
  } else {
    // Try ICMP-like via TCP
    if (c.connect(ip, 22, 300) || c.connect(ip, 23, 300)) {
      r.alive = true;
      c.stop();
    }
  }

  for (uint8_t i = 0; i < port_count && i < PS_MAX_PORTS_PER; i++) {
    uint32_t rtt = 0;
    char banner[48] = "";
    bool open = ps_scan_port(ip, ports[i], &rtt, banner, sizeof(banner));
    r.ports[r.port_count].port = ports[i];
    r.ports[r.port_count].open = open;
    r.ports[r.port_count].rtt_ms = rtt;
    strncpy(r.ports[r.port_count].banner, banner, 47);
    if (open) {
      r.open_count++;
      r.alive = true;
    }
    r.port_count++;
    delay(10);  // yield to OS
  }
  r.scan_end_ms = millis();
  return r;
}

// ── Add target IP ─────────────────────────────────────────────────────────────
static void ps_add_target(const char *ip) {
  if (g_ps.target_count >= PS_MAX_HOSTS)
    return;
  strncpy(g_ps.target_ips[g_ps.target_count++], ip, 15);
}

// ── Clear targets ─────────────────────────────────────────────────────────────
static void ps_clear_targets() {
  g_ps.target_count = 0;
}

// ── Scan all targets (blocking — run in task) ─────────────────────────────────
static void ps_scan_all(const uint16_t *ports, uint8_t port_count) {
  if (!psc_ensure_results()) {
    g_ps.state = PS_SCAN_FAILED;
    return;
  }
  g_ps.state = PS_SCAN_RUNNING;
  g_ps.result_count = 0;
  g_ps.total_open = 0;
  g_ps.scan_start_ms = millis();

  for (uint8_t i = 0; i < g_ps.target_count && g_ps.result_count < PS_MAX_HOSTS; i++) {
    strncpy(g_ps.current_ip, g_ps.target_ips[i], 15);
    PsHostResult r = ps_scan_host(g_ps.target_ips[i], ports, port_count);
    g_ps.results[g_ps.result_count++] = r;
    g_ps.total_scanned++;
    g_ps.total_open += r.open_count;
  }
  g_ps.state = PS_SCAN_DONE;
}

// ── Scan subnet (192.168.4.1-254) ─────────────────────────────────────────────
static void ps_scan_subnet(const char *base_ip) {
  ps_clear_targets();
  char ip[16];
  for (int i = 2; i <= 10; i++) {  // scan only .2-.10 to avoid blocking too long
    // %.12s bounds the base so the compiler can prove no truncation (a /24 base is
    // at most "255.255.255" = 11 chars, leaving room for ".10" in ip[16]).
    snprintf(ip, sizeof(ip), "%.12s.%d", base_ip, i);
    ps_add_target(ip);
  }
}

// ── Results JSON ──────────────────────────────────────────────────────────────
static String ps_results_json() {
  String j = "{\"state\":" + String((int)g_ps.state);
  j += ",\"total_scanned\":" + String(g_ps.total_scanned);
  j += ",\"total_open\":" + String(g_ps.total_open);
  j += ",\"results\":[";
  for (uint8_t i = 0; i < g_ps.result_count; i++) {
    if (i)
      j += ",";
    PsHostResult &r = g_ps.results[i];
    j += "{\"ip\":\"";
    j += r.ip;
    j += "\"";
    j += ",\"alive\":";
    j += r.alive ? 1 : 0;
    j += ",\"open_count\":";
    j += r.open_count;
    j += ",\"scan_ms\":";
    j += r.scan_end_ms - r.scan_start_ms;
    j += ",\"ports\":[";
    bool first_port = true;
    for (uint8_t p = 0; p < r.port_count; p++) {
      if (!r.ports[p].open)
        continue;
      if (!first_port)
        j += ",";
      first_port = false;
      PsPortResult &pr = r.ports[p];
      const char *svc = ps_service_name(pr.port);
      j += "{\"port\":";
      j += pr.port;
      j += ",\"service\":\"";
      j += (svc ? svc : "unknown");
      j += "\"";
      j += ",\"rtt\":";
      j += pr.rtt_ms;
      if (pr.banner[0]) {
        j += ",\"banner\":\"";
        j += pr.banner;
        j += "\"";
      }
      j += "}";
    }
    j += "]}";
  }
  j += "]}";
  return j;
}

// ── Async scan task ─────────────────────────────────────────────────────────
// A full scan blocks on TCP connects (up to ~16 s for one host, longer for a
// whole subnet), so it runs in its own FreeRTOS task rather than the web
// handler. The PsScanState machine lets the UI poll /api/ps/status and then
// fetch /api/ps/results once it reads PS_SCAN_DONE.
static TaskHandle_t psc_task_handle = nullptr;

static void psc_scan_task(void *) {
  ps_scan_all(g_ps.task_ports, g_ps.task_port_count);
  psc_task_handle = nullptr;
  vTaskDelete(nullptr);
}

static bool psc_scan_start_async(const uint16_t *ports, uint8_t port_count) {
  if (psc_task_handle != nullptr || (g_psp && g_ps.state == PS_SCAN_RUNNING))
    return false;  // a scan is already in flight
  if (!psc_ensure_results()) {
    if (g_psp)
      g_ps.state = PS_SCAN_FAILED;
    return false;  // no memory for the results table / state
  }
  if (port_count > PS_MAX_PORTS_PER)
    port_count = PS_MAX_PORTS_PER;
  memcpy(g_ps.task_ports, ports, (size_t)port_count * sizeof(uint16_t));
  g_ps.task_port_count = port_count;
  g_ps.state = PS_SCAN_RUNNING;
  g_ps.result_count = 0;
  g_ps.total_open = 0;
  g_ps.current_host_idx = 0;
  if (xTaskCreate(psc_scan_task, "portscan", 6144, nullptr, 4, &psc_task_handle) != pdPASS) {
    psc_task_handle = nullptr;
    g_ps.state = PS_SCAN_FAILED;
    return false;
  }
  return true;
}

// Derive the /24 base (e.g. "192.168.4") from whichever interface is up.
static void psc_local_base(char *out, size_t out_sz) {
  IPAddress ip = (WiFi.getMode() & WIFI_AP) ? WiFi.softAPIP() : WiFi.localIP();
  if (ip == IPAddress(0, 0, 0, 0))
    ip = WiFi.softAPIP();
  snprintf(out, out_sz, "%u.%u.%u", ip[0], ip[1], ip[2]);
}

// A compact, deduplicated top-20 for the quick scan.
static const uint16_t PSC_QUICK_PORTS[] = {21,   22,    23,   80,   443,  445, 3389,
                                           8080, 8443,  3306, 5432, 5900, 139, 135,
                                           1433, 27017, 6379, 5000, 9200, 8888};

// ── HTTP routes ───────────────────────────────────────────────────────────────
static void portscan_routes() {
  extern WebServer server;

  // Allocate the scanner state once, at boot, while the heap is plentiful. If it
  // can't be had, leave the routes unregistered (endpoints 404) rather than risk
  // a null dereference in a handler later.
  if (!psc_ensure_state())
    return;

  server.on("/api/ps/scan", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    if (g_ps.state == PS_SCAN_RUNNING) {
      server.send(200, "application/json", "{\"state\":1,\"busy\":1}");
      return;
    }
    String ip_arg = server.hasArg("ip") ? server.arg("ip") : "";
    if (ip_arg.length() == 0 || ip_arg == "subnet") {
      char base[16];
      psc_local_base(base, sizeof(base));
      ps_scan_subnet(base);
    } else {
      ps_clear_targets();
      ps_add_target(ip_arg.c_str());
    }
    bool ok = psc_scan_start_async(PSC_QUICK_PORTS,
                                   (uint8_t)(sizeof(PSC_QUICK_PORTS) / sizeof(PSC_QUICK_PORTS[0])));
    server.send(200, "application/json",
                ok ? "{\"state\":1,\"started\":1}" : "{\"state\":3,\"error\":\"busy\"}");
  });

  server.on("/api/ps/results", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json", ps_results_json());
  });

  server.on("/api/ps/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    char buf[176];
    snprintf(buf, sizeof(buf),
             "{\"state\":%d,\"current_ip\":\"%s\",\"targets\":%u,\"done\":%u,"
             "\"total_scanned\":%u,\"total_open\":%u}",
             (int)g_ps.state, g_ps.current_ip, (unsigned)g_ps.target_count,
             (unsigned)g_ps.result_count, (unsigned)g_ps.total_scanned, (unsigned)g_ps.total_open);
    server.send(200, "application/json", buf);
  });

  server.on("/api/ps/services", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String j = "{\"services\":[";
    for (int i = 0; PS_WELL_KNOWN[i].service; i++) {
      if (i)
        j += ",";
      j += "{\"port\":";
      j += PS_WELL_KNOWN[i].port;
      j += ",\"name\":\"";
      j += PS_WELL_KNOWN[i].service;
      j += "\"}";
    }
    j += "]}";
    server.send(200, "application/json", j);
  });

  server.on("/api/ps/clear", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    if (g_ps.state == PS_SCAN_RUNNING) {
      server.send(409, "application/json", "{\"error\":\"scan running\"}");
      return;
    }
    psc_reset();  // keeps the (possibly PSRAM) results buffer, just clears contents
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
