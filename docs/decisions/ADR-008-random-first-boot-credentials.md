# ADR-008: Random First-Boot Credentials

**Status:** Accepted
**Date:** 2026-12-04

## Context

The firmware previously shipped with hardcoded default credentials (`password` / `password`). Any device left at defaults was trivially accessible. Users who flashed and deployed without changing credentials were at risk.

## Decision

Generate unique random credentials on first boot using the ESP32 hardware RNG:

- 12-character alphanumeric dashboard password (from unambiguous charset, excluding 0/O/I/l)
- 12-character alphanumeric WiFi AP password
- 32-byte hex API key

Credentials are printed to serial once at first boot, then the plaintext password is zeroed from memory. Only the PBKDF2 hash is stored in NVS.

## Consequences

- Every device has unique credentials out of the box.
- Users must have serial access on first boot to retrieve their password, or use the credential reset API.
- Credential version (`AM_CRED_VER`) bumped to "3" to force regeneration on firmware update from older versions.
- Login page updated to explain that the password is shown on serial at first boot.
