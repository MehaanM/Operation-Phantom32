# Data Flow — Phantom32

## HTTP Request Flow

```text
Client (browser/API)
  │
  ▼
┌─────────────────┐
│   WebServer      │  Port 80 on 192.168.4.1
│   (ESP32)        │
└────────┬────────┘
         │
         ▼
┌─────────────────┐     ┌──────────────────┐
│  auth_check()   │────▶│  Rate Limiter    │
│  (auth_manager) │     │  (per-IP bucket) │
└────────┬────────┘     └──────────────────┘
         │
    ┌────┴────┐
    │ Auth?   │
    ├─Yes─────┼──────────────────────────────┐
    │         │                              │
    ▼         ▼                              ▼
 /login    /api/*                      /api/auth/*
 (public)  (module routes)             (CSRF required)
           │                              │
           ▼                              ▼
    ┌──────────────┐              ┌───────────────┐
    │ Module Start/ │              │ CSRF Check    │
    │ Stop/Status   │              │ (X-CSRF-Token │
    └──────┬───────┘              │  or body)     │
           │                      └───────┬───────┘
           ▼                              │
    ┌──────────────┐                      ▼
    │ FreeRTOS     │              ┌───────────────┐
    │ Task Launch  │              │ Credential    │
    │              │              │ Update (NVS)  │
    └──────────────┘              └───────────────┘
```

## Module Lifecycle

```text
Module Header (.h)
  │
  ├── Static state (g_<mod>_*)
  ├── FreeRTOS task function
  ├── start() → xTaskCreate
  ├── stop()  → task delete + cleanup
  ├── routes() → server.on() registration
  └── status → JSON via /api/<mod>/status
```

## WiFi Frame Processing

```text
┌─────────────┐    promiscuous     ┌──────────────┐
│  802.11 Air │───────────────────▶│  Callback    │
│  Interface  │    mode callback   │  (wifi_sniffer│
└─────────────┘                    │   _packet_cb) │
                                   └──────┬───────┘
                                          │
                                          ▼
                                   ┌──────────────┐
                                   │ Frame Parse  │
                                   │ (type/subtype│
                                   │  extraction) │
                                   └──────┬───────┘
                                          │
                         ┌────────────────┼────────────────┐
                         ▼                ▼                ▼
                  ┌────────────┐  ┌────────────┐  ┌────────────┐
                  │ Device     │  │ Deauth     │  │ Probe      │
                  │ Tracker    │  │ Detector   │  │ Harvester  │
                  │ (mgmt)     │  │ (deauth)   │  │ (probe req)│
                  └────────────┘  └────────────┘  └────────────┘
```

## BLE Scan Processing

```text
┌─────────────┐                    ┌──────────────────────┐
│  BLE Radio  │───────────────────▶│ NimBLEAdvertisedDevice│
└─────────────┘   scan callback    │ Callbacks             │
                                   └──────────┬───────────┘
                                              │
                              ┌───────────────┼───────────────┐
                              ▼               ▼               ▼
                       ┌────────────┐  ┌────────────┐  ┌────────────┐
                       │ Tracker    │  │ Skimmer    │  │ BLE Chaos  │
                       │ Scanner    │  │ Detector   │  │ (broadcast)│
                       └────────────┘  └────────────┘  └────────────┘
```

## Credential Storage

```text
First Boot
  │
  ▼
┌─────────────────────┐
│ esp_random() → 12   │
│ alphanumeric chars   │
│ (dashboard + WiFi   │
│  passwords separate) │
└──────────┬──────────┘
           │
           ├──▶ Serial output (once, plaintext)
           │
           ▼
┌─────────────────────┐
│ PBKDF2-HMAC-SHA256  │
│ 100,000 iterations  │
│ 128-bit random salt │
└──────────┬──────────┘
           │
           ▼
┌─────────────────────┐
│ NVS (flash)         │
│ ├── ap_pass_h (hash)│
│ ├── ap_pass_s (salt)│
│ ├── ap_wifi_pw      │
│ ├── api_key         │
│ └── am_cred_ver     │
└─────────────────────┘
```

## Safety System

```text
┌──────────────┐
│ safety.h     │
│              │
│ tx_budget    │──▶ Per-module frame-per-second limit
│ autostop     │──▶ Timer-based automatic module shutdown
│ channel_lock │──▶ Restrict to legal channel range
│ power_clamp  │──▶ Enforce TX power ceiling
│ block_list   │──▶ MAC addresses never to target
└──────────────┘
```
