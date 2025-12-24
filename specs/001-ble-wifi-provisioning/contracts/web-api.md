# Web API Contract

**Base URL**: `http://<device-ip>/`

## Endpoints

### 1. Get Device Status
- **Path**: `/api/status`
- **Method**: `GET`
- **Description**: Retrieve current device status including hardware info.
- **Response**: `200 OK`
- **Body**:
  ```json
  {
    "system": {
      "chip": "ESP32-S3",
      "uptime": 12345,
      "heap_free": 150000,
      "time": "2025-12-25 14:30:00"
    },
    "wifi": {
      "ssid": "MyWiFi",
      "ip": "192.168.1.105",
      "mac": "AA:BB:CC:DD:EE:FF",
      "rssi": -65
    },
    "ble": {
      "connected": false,
      "bonded_devices": 1
    }
  }
  ```

### 2. Static Dashboard
- **Path**: `/`
- **Method**: `GET`
- **Description**: Serves `index.html` (embedded in firmware) which fetches `/api/status` via AJAX/Fetch API to display the dashboard.

