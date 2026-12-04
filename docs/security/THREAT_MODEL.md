# Threat Model — Phantom32

## System Overview

Phantom32 is an ESP32-based WiFi/BLE security research toolkit that runs as a standalone access point. It provides a web-based dashboard and API for controlling security research modules.

## Trust Boundaries

```
┌─────────────────────────────────────────────┐
│ ESP32 SoC                                   │
│  ┌─────────────────────────────────────┐    │
│  │ Firmware (trusted)                  │    │
│  │  - FreeRTOS tasks                   │    │
│  │  - NVS credential store             │    │
│  │  - PBKDF2 key derivation            │    │
│  │  - Session management               │    │
│  └───────────┬─────────────────────────┘    │
│              │ HTTP (port 80)                │
│  ════════════╪══════════════════════════     │
│  TRUST       │ BOUNDARY                     │
│  ════════════╪══════════════════════════     │
│              │                               │
│  ┌───────────▼─────────────────────────┐    │
│  │ WiFi AP clients (untrusted)         │    │
│  │  - Browser dashboard users          │    │
│  │  - API consumers                    │    │
│  │  - Rogue clients                    │    │
│  └─────────────────────────────────────┘    │
│                                              │
│  ┌─────────────────────────────────────┐    │
│  │ Radio environment (untrusted)       │    │
│  │  - Monitored WiFi frames            │    │
│  │  - BLE advertisements               │    │
│  │  - Probe requests/responses         │    │
│  └─────────────────────────────────────┘    │
│                                              │
│  ┌─────────────────────────────────────┐    │
│  │ Serial/USB (physical access)        │    │
│  │  - Firmware flashing                │    │
│  │  - Debug output                     │    │
│  │  - First-boot credential display    │    │
│  └─────────────────────────────────────┘    │
└─────────────────────────────────────────────┘
```

## Threat Actors

| Actor | Access | Motivation |
|-------|--------|------------|
| Authorized researcher | WiFi AP password + dashboard password | Legitimate use |
| Rogue AP client | WiFi AP password only (shared/observed) | Unauthorized tool control |
| Nearby attacker | Radio proximity, no AP access | Disrupt research, hijack device |
| Physical attacker | USB/serial access | Extract credentials, flash malicious firmware |

## Attack Surfaces

### 1. WiFi AP Authentication
- **Risk**: AP password is shared with anyone who needs dashboard access
- **Mitigation**: Per-device random password generated at first boot, WPA2-PSK
- **Residual risk**: Password visible on serial at first boot; anyone with serial access gets it

### 2. HTTP API (port 80)
- **Risk**: All 3800+ API endpoints accessible to any AP client
- **Mitigation**: Session-based authentication on every `/api/` route, PBKDF2 password hashing, IP lockout after 5 failures, 30-min session TTL
- **Residual risk**: HTTP (not HTTPS) — credentials sent in cleartext over WiFi

### 3. Session Tokens
- **Risk**: Token theft via network sniffing (HTTP, not HTTPS)
- **Mitigation**: HttpOnly + SameSite=Strict cookies, constant-time comparison, 32-byte random tokens, no query parameter acceptance
- **Residual risk**: WiFi traffic is cleartext; attacker on same AP can sniff cookies

### 4. Serial Output
- **Risk**: Credentials printed to serial at first boot
- **Mitigation**: Shown only once, API key redacted after boot, password not recoverable from NVS hash
- **Residual risk**: First-boot output is unprotected if serial is monitored

### 5. NVS Storage
- **Risk**: Credential extraction from flash dump
- **Mitigation**: Only PBKDF2 hash stored (100K iterations, random 128-bit salt), plaintext never persisted
- **Residual risk**: WiFi password stored in cleartext in NVS (required by WiFi stack)

### 6. Radio Frame Parsing
- **Risk**: Malformed 802.11/BLE frames causing buffer overflows
- **Mitigation**: Length checks (min 24 bytes for 802.11), bounded IE parsing, fixed-size buffers
- **Residual risk**: Complex parsing logic across many modules

### 7. CSRF
- **Risk**: Authenticated user's browser tricked into sending state-changing requests
- **Mitigation**: CSRF tokens on credential change/reset endpoints, SameSite=Strict cookies
- **Residual risk**: Not all POST endpoints require CSRF tokens (module start/stop)

## Accepted Risks

1. **No TLS**: ESP32 WebServer runs HTTP only. The AP is a closed network, but traffic is sniffable by anyone on the AP. TLS would require certificate management impractical on a standalone device.

2. **Single-user model**: One password controls all functionality. No role separation. Appropriate for a personal research tool, not a multi-user system.

3. **WiFi password in NVS cleartext**: Required by the ESP32 WiFi stack. Physical flash access compromises the AP password.

4. **No firmware signing**: OTA updates do not verify firmware signatures. An attacker who gains dashboard access can flash arbitrary firmware.
