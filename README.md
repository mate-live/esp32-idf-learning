# BLE WiFi Provisioning & Time Sync

This project implements a BLE-based WiFi provisioning system for ESP32-S3 using ESP-IDF.

## Features

- **BLE Provisioning**: Send WiFi SSID and Password via BLE GATT Service.
- **Auto-Connect**: Stores credentials in NVS and auto-connects on boot.
- **Time Sync**: Synchronizes system time via SNTP after WiFi connection.
- **Web Dashboard**: View device status and logs via a local web server.
- **BLE Control**: Reboot, Sync Time, and Toggle Web Server via BLE.

## Usage

1. **Build & Flash**:
   ```bash
   idf.py build flash monitor
   ```

2. **Connect via BLE**:
   - Use "nRF Connect" or "LightBlue" app.
   - Scan for "ESP-Provis".
   - Connect to the device.

3. **Provision WiFi**:
   - Service UUID: `00000001-1212-efde-1523-785feabcd123`
   - Write SSID to Char UUID: `...0002...`
   - Write Password to Char UUID: `...0003...`

4. **Status & Control**:
   - Read Status from Char UUID: `...0005...`
   - Send Commands to Char UUID: `...0004...` (e.g., `sync_time`, `reboot`)
   - Visit `http://<device-ip>/` for the Web Dashboard.

## Dependencies

- ESP-IDF v5.x
- NimBLE (Bluetooth Stack)
- esp_wifi, esp_http_server, cJSON
