# Quickstart: BLE WiFi Provisioning

## Prerequisites
- ESP-IDF v5.0+ installed.
- ESP32-S3 DevKit connected via USB.
- Smartphone with "nRF Connect" or "LightBlue" app.

## Build & Flash

1. **Set Target**:
   ```bash
   idf.py set-target esp32s3
   ```

2. **Configuration**:
   ```bash
   idf.py menuconfig
   # Enable Bluetooth -> NimBLE
   # Enable WiFi
   # Check Partition Table (ensure enough space for app)
   ```

3. **Build & Flash**:
   ```bash
   idf.py build flash monitor
   ```

## Usage

1. **Boot**: Watch serial monitor. Device should log "BLE Advertising".
2. **Connect**: Open nRF Connect, find "ESP-Provis", connect.
3. **Provision**:
   - Write your WiFi SSID to Characteristic `...0002...`
   - Write your WiFi Password to Characteristic `...0003...`
4. **Verify**:
   - Serial log shows "Connecting to WiFi..." -> "Connected".
   - Serial log shows "Time synchronized: ..."
   - Refresh Characteristic `...0005...` (Status) to see IP address.
5. **Web Dashboard**:
   - Open Browser to `http://<ip-address>/`.
   - View device status.
6. **Control**:
   - Write `{"cmd": "reboot"}` to Characteristic `...0004...` to test control.

