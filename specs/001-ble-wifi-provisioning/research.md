# Research: BLE WiFi Provisioning & Time Sync

## Decisions

### 1. Bluetooth Stack: NimBLE (Host) + Controller
- **Decision**: Use the NimBLE host stack provided by ESP-IDF (`component/nimble`).
- **Rationale**: NimBLE is lighter on RAM and Flash than Bluedroid, which is critical when running WiFi, SSL (for HTTPS/SNTP), and a Web Server simultaneously on the ESP32-S3. It also has a more modern, callback-based API that fits well with C++ wrappers.
- **Alternatives**: Bluedroid (Classic/Standard, heavier), ESP-Hosted (for Linux host).

### 2. Provisioning Method: Custom GATT Service
- **Decision**: Implement a custom GATT service for credential transfer and device control.
- **Rationale**: While `wifi_provisioning` exists, the user requires post-provisioning control (Time Sync, Reboot, Web Server toggle) via the same BLE interface. A unified custom service provides a cohesive learning experience and allows extending the protocol for "other hardware modules" as requested.
- **Alternatives**: `wifi_provisioning` component (Limited to provisioning only, would require a *second* service for control, complicating the app).

### 3. Web Server: `esp_http_server` with C++ Wrapper
- **Decision**: Wrap the native C `esp_http_server` API in a C++ `WebServer` class.
- **Rationale**: Keeps the C++ object-oriented architecture consistent. The C API is robust and supports concurrent connections.
- **Implementation Detail**: Use `user_ctx` to pass the `this` pointer to C static callback functions to route requests to C++ member methods.

### 4. Storage: NVS (Non-Volatile Storage)
- **Decision**: Use `nvs_flash` and `nvs_handle` APIs.
- **Rationale**: Native ESP-IDF key-value storage. Perfect for small strings like SSID/Password and flags.

### 5. Time Sync: ESP-SNTP
- **Decision**: Use `esp_sntp` (LwIP SNTP module).
- **Rationale**: Built-in, minimal overhead, integrates directly with system time (`gettimeofday`).

## Unknowns Resolution

- **C++ BLE Wrapper**: Confirmed no "official" C++ wrapper in IDF core; will implement `BleManager` class wrapping NimBLE C API.
- **JSON Support**: `cJSON` is available in IDF and will be used for Web API responses and complex BLE status updates.

