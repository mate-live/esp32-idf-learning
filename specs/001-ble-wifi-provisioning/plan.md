# Implementation Plan: BLE WiFi Provisioning & Time Sync

**Branch**: `001-ble-wifi-provisioning` | **Date**: 2025-12-25 | **Spec**: [specs/001-ble-wifi-provisioning/spec.md](spec.md)
**Input**: Feature specification from `/specs/001-ble-wifi-provisioning/spec.md`

## Summary

Implement BLE-based WiFi provisioning where the ESP32-S3 acts as a GATT server to receive credentials. Store credentials in NVS for auto-connection on boot. Synchronize time via SNTP upon connection. Expose device status via a local Web Server and allow BLE control of WiFi/Time/Reboot.

## Technical Context

**Language/Version**: C++ (ESP-IDF v5.x compatible C++17)
**OS**: FreeRTOS (Native ESP-IDF implementation)
**Primary Dependencies**:
- `esp_wifi`, `esp_event`, `nvs_flash` (Core)
- `nimble` (Bluetooth Low Energy Stack)
- `esp_http_server` (Web Server)
- `esp_sntp` (Time Sync)
- `cJSON` (JSON serialization for API)

**Storage**: NVS (Non-Volatile Storage) Key-Value pairs in Flash. **No external database**.
**Testing**: Manual verification with BLE App / Serial Monitor. Unit tests via Unity.
**Target Platform**: ESP32-S3 (Xtensa/RISC-V) running FreeRTOS.
**Project Type**: ESP-IDF Firmware (Embedded)
**Performance Goals**: BLE advertising < 5s after boot. WiFi connect < 5s after provisioning.
**Constraints**: 2.4GHz WiFi only. RAM/Flash constrained environment.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- [x] **Modular Hardware**: WiFi/BLE/SNTP logic decoupled from app_main.
- [x] **Connectivity**: Uses internal WiFi/BLE as primary transport.
- [x] **Self-Contained**: Implemented as a component or distinct source modules.
- [x] **Observability**: Uses `ESP_LOGx` for debugging.

## Project Structure

### Documentation (this feature)

```text
specs/001-ble-wifi-provisioning/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
├── contracts/           # Phase 1 output
└── tasks.md             # Phase 2 output
```

### Source Code (repository root)

```text
main/
├── CMakeLists.txt
├── Kconfig.projbuild
├── main.cpp                # App entry point
├── wifi_manager.cpp        # WiFi & SNTP logic
├── wifi_manager.h
├── ble_manager.cpp         # BLE NimBLE logic
├── ble_manager.h
├── web_server.cpp          # HTTP Server & API
└── web_server.h

# Dependencies managed via idf_component.yml (if any external)
```

**Structure Decision**: Monolithic `main/` directory for this learning project, using C++ classes for separation of concerns (`WifiManager`, `BleManager`, `WebServer`).

## Complexity Tracking

> **Fill ONLY if Constitution Check has violations that must be justified**

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| None | | |
