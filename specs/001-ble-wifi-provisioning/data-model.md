# Data Structures & Storage: BLE WiFi Provisioning

## NVS Storage (Non-Volatile)
Namespace: `storage` (Key-Value pairs in Flash)

| Key | Type | C++ Type | Description |
|-----|------|----------|-------------|
| `ssid` | String | `std::string` | WiFi SSID (max 32 chars) |
| `password` | String | `std::string` | WiFi Password (max 64 chars) |
| `is_prov` | Blob/u8 | `bool` | Flag indicating if valid credentials exist |

## Runtime State (RAM)
Managed by `DeviceManager` singleton.

| Field | C++ Type | Description |
|-------|----------|-------------|
| `wifi_state` | `enum WifiState` | `DISCONNECTED`, `CONNECTING`, `CONNECTED`, `FAIL` |
| `ip_address` | `char[16]` | IPv4 Address (e.g., "192.168.1.100") |
| `ble_state` | `enum BleState` | `IDLE`, `ADVERTISING`, `CONNECTED` |
| `ble_client_addr`| `std::string` | MAC address of connected BLE central |
| `web_server_on` | `bool` | True if HTTP server is running |
| `system_time` | `time_t` | Unix timestamp (0 if not synced) |

## Bonding Info (NVS Managed by NimBLE)
Managed internally by NimBLE stack logic (stored in NVS `nvs_bond` partition usually).

