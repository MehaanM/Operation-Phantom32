# Security Architecture — Phantom32

## Defense Layers

```
┌──────────────────────────────────────────────┐
│ Layer 1: Network Access (WPA2-PSK)           │
│   Per-device random WiFi password            │
│   WPA2 encryption on all AP traffic          │
├──────────────────────────────────────────────┤
│ Layer 2: Authentication (PBKDF2 sessions)    │
│   Every /api/ route requires valid session   │
│   100K-iteration PBKDF2 password hashing     │
│   IP lockout after 5 failures                │
├──────────────────────────────────────────────┤
│ Layer 3: Request Validation                  │
│   Input validation on all parameters         │
│   Rate limiting per endpoint                 │
│   CSRF tokens on credential endpoints        │
├──────────────────────────────────────────────┤
│ Layer 4: Session Integrity                   │
│   32-byte random tokens                      │
│   HttpOnly + SameSite=Strict cookies         │
│   30-minute idle timeout                     │
│   Constant-time token comparison             │
├──────────────────────────────────────────────┤
│ Layer 5: Credential Storage                  │
│   PBKDF2 hash only in NVS (no plaintext)     │
│   Per-device random salt                     │
│   New salt on every password change           │
│   API key separate from dashboard password   │
└──────────────────────────────────────────────┘
```

## Module Security Model

All 1,448 security research modules follow a uniform pattern:

1. **Auth enforcement**: Every module API route checks `auth_check()` before processing
2. **Safety system**: Global rate limiting and auto-stop prevent resource exhaustion
3. **Single-active constraint**: Only one active tool at a time (prevents resource conflicts)
4. **FreeRTOS isolation**: Each module runs in its own task with bounded stack (4KB default)
5. **Heap watchdog**: Automatic tool shutdown at 16KB free heap (critical threshold)

## Input Validation

The `input_validator.h` module provides:
- Integer range validation (`iv_check_int_range`)
- String length bounds
- JSON field extraction with bounds checking
- MAC address format validation

## Rate Limiting

The `rate_limiter_adv.h` module provides:
- Global rate limiting across all endpoints
- Per-tool configurable limits
- Sliding window counters

## Cryptographic Primitives

| Operation | Implementation |
|-----------|---------------|
| Password hashing | mbedtls PBKDF2-HMAC-SHA256 |
| Random generation | `esp_fill_random()` (hardware RNG) |
| Token generation | 32 bytes from hardware RNG → hex |
| Password generation | 12 chars from unambiguous alphanumeric charset via hardware RNG |
| String comparison | Constant-time XOR (`am_ct_strcmp`) |

## Known Limitations

1. **HTTP only**: No TLS/HTTPS. WiFi encryption (WPA2) is the transport security layer.
2. **No certificate pinning**: OTA updates fetch firmware over HTTP without signature verification.
3. **RAM-only sessions**: All sessions lost on reboot (by design — limits exposure window).
4. **Single-user**: No role-based access control. Single password controls all functionality.
5. **No audit log**: Authentication events logged to serial only, not persisted.
