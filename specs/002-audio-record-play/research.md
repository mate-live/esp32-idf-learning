# Research: Audio Recording & Playback

## Decisions

### 1. I2S Configuration: Duplex vs. Simplex
- **Decision**: Use **Standard Duplex I2S** on I2S0 (ESP32-S3 supports independent TX/RX slots on same port).
- **Rationale**: INMP441 (Mic) and MAX98357A (Amp) are both I2S Standard peripherals. PCM5102 is also I2S Standard.
- **Hardware Compatibility**:
  - **MAX98357**: Needs BCLK, LRC (WS), DIN. (No MCLK needed).
  - **PCM5102**: Needs BCK, LCK (WS), DIN. Usually needs MCLK (System Clock), but often SCK pin on module generates it internally from BCK or can use ESP32-S3's MCLK output on GPIO0/1/3.
- **Pinout Strategy**: Use Kconfig to define:
  - `I2S_BCLK`, `I2S_WS`, `I2S_DO` (Speaker), `I2S_DI` (Mic).
  - Optional `I2S_MCLK` config if PCM5102 needs explicit clock (default disabled for MAX98357).

### 2. MP3 Decoding: `minimp3`
- **Decision**: Use `minimp3` (single header library) or ESP-IDF component wrapper.
- **Rationale**: Lightweight, easy to integrate into a monolithic `components/` or `main/` source. ESP-ADF is too heavy for this specific "learning" scope.
- **Implementation**: Wrap `minimp3_ex` APIs in `Mp3Decoder` class.

### 3. Audio Format: 16kHz, 16-bit, Mono
- **Decision**: Standardize on 16kHz/16-bit Mono.
- **Rationale**:
  - INMP441 is mono (L/R select).
  - MAX98357 mixes L+R or takes one channel.
  - 16kHz is sufficient for voice recognition (Whisper/TensorFlow Lite Micro).
  - Saves PSRAM compared to 44.1kHz Stereo.

### 4. Storage: PSRAM Partition
- **Decision**: Use a large static buffer in PSRAM for "Recording" and "MP3 File".
- **Rationale**: ESP32-S3 usually has 2MB/8MB PSRAM. 10 seconds of 16kHz/16-bit mono = 320KB. Plenty of room.
- **Mechanism**:
  - `g_audio_buffer`: Large array in `.ext_ram.bss`.
  - Web Server uploads MP3 -> `g_mp3_buffer`.
  - Recording -> `g_wav_buffer`.

### 5. Volume Control: Software Digital Gain
- **Decision**: Implement software bit-shifting or float scaling for volume (0-10).
- **Rationale**: MAX98357A has no I2C volume control (it's a dumb amp). PCM5102 is also dumb DAC.
- **Method**: `output_sample = input_sample * (volume / 10.0f)`.

## Unknowns Resolution

- **Pins**: User requested flexible modification. -> **Solution**: `Kconfig.projbuild` with integer inputs for all I2S pins.
- **Web Control**: -> **Solution**: Endpoints `/api/record/start`, `/api/record/stop`, `/api/play/wav`, `/api/play/mp3`, `/api/volume`.


