# Authentication Architecture — Phantom32

## Credential Types

| Credential | Purpose | Storage | Generation |
|-----------|---------|---------|------------|
| Dashboard password | Web UI login | PBKDF2-HMAC-SHA256 hash in NVS | Random 12-char alphanumeric at first boot |
| AP WiFi password | WPA2-PSK network access | Cleartext in NVS (WiFi stack requirement) | Random 12-char alphanumeric at first boot |
| API key | Scripted/automated access | Cleartext in NVS | Random 32-byte hex at first boot |
| Session token | Active session identity | RAM only (volatile) | Random 32-byte hex per login |
| CSRF token | Prevent cross-site request forgery | RAM only (volatile) | Random 32-byte hex, rotated per auth status request |

## Password Hashing

- Algorithm: PBKDF2-HMAC-SHA256
- Iterations: 100,000 (~1s on ESP32 @ 240 MHz)
- Salt: 128-bit random, per-device, stored in NVS
- Derived key: 256-bit
- New random salt generated on every password change or credential reset

## Session Management

- Max concurrent sessions: 8
- Session TTL: 30 minutes (idle timeout)
- Token transport: `Cookie: phantom32_token=<hex>` or `Authorization: Bearer <hex>`
- Cookie flags: `HttpOnly; SameSite=Strict; Path=/`
- Token NOT accepted via query parameter (prevents log leakage)
- All sessions invalidated on password change or credential reset

## Authentication Flow

```
Client                          Phantom32
  │                                │
  ├─── GET /login ────────────────►│  Serve login page
  │◄── 200 HTML ──────────────────┤
  │                                │
  ├─── POST /login ───────────────►│  Check IP lockout
  │    {"password":"..."}          │  PBKDF2 hash submitted password
  │                                │  Constant-time compare with stored hash
  │                                │  On fail: record failure, 500ms delay
  │                                │  On 5 failures: lock IP for 300s
  │◄── 200 + Set-Cookie ─────────┤  On success: allocate session, set cookie
  │                                │
  ├─── GET /api/... ──────────────►│  Extract token from Cookie or Bearer
  │    Cookie: phantom32_token=X   │  Find session, check TTL
  │                                │  Refresh idle timer
  │◄── 200 JSON ──────────────────┤
  │                                │
  ├─── POST /api/auth/change-pw ──►│  Verify auth + CSRF token
  │    + X-CSRF-Token: Y           │  Verify old password
  │                                │  Generate new salt, derive new hash
  │                                │  Invalidate all sessions
  │◄── 200 OK ────────────────────┤
```

## API Key Authentication

API keys bypass the session mechanism for scripted access:

```
Client                          Phantom32
  │                                │
  ├─── GET /api/... ──────────────►│  Check X-Phantom32-Key header
  │    X-Phantom32-Key: <hex>      │  Constant-time compare
  │◄── 200 JSON ──────────────────┤  No session created
```

API keys are NOT accepted via query parameters to prevent leakage in server logs.

## IP Lockout

- Threshold: 5 failed login attempts
- Lockout duration: 300 seconds (5 minutes)
- Tracking capacity: 16 IP addresses
- Failed API key attempts count toward lockout
- Successful login clears failure count

## CSRF Protection

State-changing credential endpoints require a CSRF token:
- `POST /api/auth/reset-creds`
- `POST /api/auth/change-password`
- `POST /api/auth/change-wifi-password`

CSRF tokens are obtained from `GET /api/auth/status` (rotated per request) and submitted via `X-CSRF-Token` header or `csrf_token` field in JSON body.

## Credential Lifecycle

### First Boot
1. Generate random 12-char dashboard password
2. Generate random 12-char WiFi password
3. Generate random API key
4. Hash dashboard password with PBKDF2 + random salt
5. Store hash, salt, WiFi password, API key in NVS
6. Print credentials to serial (one time only)

### Password Change (via API)
1. Verify current session and CSRF token
2. Verify old password via PBKDF2
3. Enforce minimum 8-character length
4. Generate new random salt
5. Derive new PBKDF2 hash
6. Update NVS
7. Invalidate all sessions

### Credential Reset (via API)
1. Verify current session and CSRF token
2. Generate new random password, salt, and API key
3. Update NVS
4. Invalidate all sessions
5. Return new password in response (shown once)

### Credential Version Migration
Bumping `AM_CRED_VER` forces a one-time regeneration of all credentials on next boot, used when the credential scheme changes.
