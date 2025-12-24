# Quickstart: Audio Recording & Playback

## Prerequisites
- ESP32-S3 DevKit
- INMP441 Microphone Module
- MAX98357A / PCM5102 Module + Speaker
- Wires

## Wiring (Default)
*Can be changed in `idf.py menuconfig` -> Audio Configuration*

| ESP32-S3 Pin | INMP441 (Mic) |
|--------------|---------------|
| GPIO 42      | SD            |
| GPIO 41      | WS            |
| GPIO 40      | SCK           |
| GND          | L/R           |
| 3.3V         | VDD           |

| ESP32-S3 Pin | MAX98357A (Spk) |
|--------------|-----------------|
| GPIO 39      | BCLK            |
| GPIO 38      | LRC             |
| GPIO 37      | DIN             |
| 5V           | VIN             |
| GND          | GND             |

## Usage

1. **Configure**:
   ```bash
   idf.py menuconfig
   # Go to "Audio Configuration"
   # Verify/Change Pin assignments if needed
   ```

2. **Build & Flash**:
   ```bash
   idf.py build flash monitor
   ```

3. **Web Control**:
   - Connect to WiFi (via BLE if not already).
   - Go to `http://<device-ip>/`.
   - Use UI buttons to:
     - **Record**: Click "Start Record", talk for 5s, "Stop Record".
     - **Play WAV**: Click "Play Recording".
     - **Volume**: Slider 0-10.
     - **Upload MP3**: Select file -> Upload.
     - **Play MP3**: Click "Play MP3".

