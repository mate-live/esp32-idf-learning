# BLE GATT Service Contract

**Service Name**: ESP Provisioning & Control
**UUID**: `00000001-1212-efde-1523-785feabcd123` (128-bit Custom)

## Characteristics

### 1. SSID
- **UUID**: `00000002-1212-efde-1523-785feabcd123`
- **Props**: `WRITE`
- **Format**: UTF-8 String (Max 32 bytes)
- **Description**: Target WiFi SSID. Writing this buffers the value.

### 2. Password
- **UUID**: `00000003-1212-efde-1523-785feabcd123`
- **Props**: `WRITE`
- **Format**: UTF-8 String (Max 64 bytes)
- **Description**: Target WiFi Password. Writing this triggers the connection attempt (if SSID is set).

### 3. Control Command
- **UUID**: `00000004-1212-efde-1523-785feabcd123`
- **Props**: `WRITE`
- **Format**: JSON String
- **Description**: Send commands to the device.
- **Payload Schema**:
  ```json
  {
    "cmd": "sync_time" | "reboot" | "wifi_disconnect" | "web_server_toggle"
  }
  ```

### 4. Device Status
- **UUID**: `00000005-1212-efde-1523-785feabcd123`
- **Props**: `READ` | `NOTIFY`
- **Format**: JSON String
- **Description**: Real-time status.
- **Payload Schema**:
  ```json
  {
    "wifi": {
      "state": "CONNECTED",
      "ip": "192.168.1.105",
      "mac": "AA:BB:CC:DD:EE:FF"
    },
    "ble": {
      "connected": true,
      "mac": "11:22:33:44:55:66"
    },
    "time": "2025-12-25 10:00:00",
    "web_server": true
  }
  ```

