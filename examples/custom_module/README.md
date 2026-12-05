# Example: Custom Module

This example demonstrates how to build and integrate a new tool module into
Phantom32.

## Structure

- `custom_module.h` — the header-only module implementation

## Key Patterns

### LITE-aware buffer sizing

```cpp
#ifdef PHANTOM32_LITE
static constexpr size_t CM_MAX_ENTRIES = 16;
#else
static constexpr size_t CM_MAX_ENTRIES = 64;
#endif
```

Classic ESP32 boards (WROOM, WROVER) define `PHANTOM32_LITE` to reduce DRAM
usage. Always gate large buffers behind this flag.

### JSON export for the dashboard

Every module that exposes state to the web UI implements `exportJson()`:

```cpp
size_t exportJson(char *buf, size_t bufLen) const;
```

This is called by the HTTP API handler to serialize module state. The buffer
is stack-allocated by the caller (typically 1–4 KB).

### Integration checklist

1. Add `#include "custom_module.h"` to `main.cpp`
2. Call `module.init()` during `setup()`
3. Register an API route: `server.on("/api/custom", HTTP_GET, handler)`
4. Add a feature card to `website/index.html`
5. Add a test file: `test/test_custom_module/test_custom_module.cpp`
6. Update the module count in the website hero section

## Testing

```bash
# Run all native tests
pio test -e native -v

# Run only your module's tests
pio test -e native --filter test_custom_module -v
```
