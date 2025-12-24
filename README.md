# ESP32-S3 Audio Recorder & Player (with BLE WiFi Provisioning)

This project implements an Audio Recording and Playback system on ESP32-S3, integrated with BLE WiFi Provisioning.

## Features

- **Audio Recording**: Record audio from I2S Microphone (INMP441) to PSRAM (WAV format).
- **Audio Playback**: Play WAV or MP3 files from PSRAM to I2S Speaker (MAX98357A / PCM5102).
- **Loopback Test**: Real-time audio loopback for hardware testing.
- **Web Interface**: Control recording, playback, volume, upload MP3s, and download recordings via Web API.
- **BLE Provisioning**: Send WiFi SSID and Password via BLE GATT Service.

## Hardware Pinout (Default)

Pin configuration can be changed via `idf.py menuconfig` -> `Audio Configuration`.

| Peripheral | Pin Function | Default GPIO | Note |
| :--- | :--- | :--- | :--- |
| **Microphone** | I2S_SD (Data In) | GPIO 40 | INMP441 SD |
| (INMP441) | I2S_WS (L/R) | GPIO 41 | INMP441 WS |
| | I2S_BCK (BCLK) | GPIO 42 | INMP441 SCK |
| **Speaker** | I2S_DOUT (Data Out) | GPIO 37 | MAX98357 DIN |
| (MAX98357A) | I2S_LRCK (WS) | GPIO 38 | MAX98357 LRC |
| | I2S_BCK (BCLK) | GPIO 39 | MAX98357 BCLK |
| | MCLK | N/A | Optional for PCM5102 |

## Usage

1. **Build & Flash**:
   ```bash
   idf.py build flash monitor
   ```

2. **Provision WiFi**:
   - Use "nRF Connect" or "LightBlue" app to connect to "ESP-Provis".
   - Write SSID and Password to respective characteristics.

3. **Web Control**:
   - Visit `http://<device-ip>/` (IP is logged in serial monitor).
   - **Record**:
     - POST `/api/record` `{"action": "start"}` / `{"action": "stop"}`
   - **Play**:
     - POST `/api/play` `{"action": "wav"}` / `{"action": "mp3"}` / `{"action": "stop"}`
   - **Loopback**:
     - POST `/api/record` `{"action": "loopback_start"}` / `{"action": "loopback_stop"}`
   - **Volume**:
     - POST `/api/volume` `{"level": 5}` (0-10)
   - **File Management**:
     - Upload MP3: POST `/api/upload/mp3` (Binary Body)
     - Download WAV: GET `/api/download/wav`

## Dependencies

- `minimp3`: MP3 Decoding library.
- `esp_driver_i2s`: I2S Driver.
- `esp_http_server`: Web API.
