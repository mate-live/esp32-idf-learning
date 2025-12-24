# Implementation Plan: Audio Recording & Playback

**Branch**: `002-audio-record-play` | **Date**: 2025-12-25 | **Spec**: [specs/002-audio-record-play/spec.md](spec.md)
**Input**: Feature specification from `/specs/002-audio-record-play/spec.md`

## Summary

Implement audio I/O using I2S standard. Record from INMP441 (I2S Mic) to WAV format in PSRAM. Play WAV/MP3 from PSRAM to MAX98357 (internal DAC) OR PCM5102 (external DAC) via I2S. Since both are I2S standard, the same driver works, but PCM5102 might need an extra MCLK pin (or internal clock gen). Integrate with Web Server for control and file management. Pin configuration managed via Kconfig to swap between hardware setups.

## Technical Context

**Language/Version**: C++ (ESP-IDF v5.x compatible C++17)
**OS**: FreeRTOS
**Primary Dependencies**:
- `esp_driver_i2s` (standard audio driver)
- `esp_http_server` (Web Control)
- `esp_partition` / `esp_psram` (Storage)
- `minimp3` or `libmad` (MP3 Decoding - NEEDS CLARIFICATION: Which is standard in IDF?)
- `wav_header` utility (Custom implementation for WAV headers)

**Storage**: PSRAM (SPI RAM) for temporary audio buffers (Recording/Playback).
**Testing**: Loopback test, Web Interface verification.
**Target Platform**: ESP32-S3
**Performance Goals**: 16kHz/16-bit Mono Recording/Playback. Low latency loopback < 200ms.
**Constraints**: 
- GPIO conflicts with PSRAM (Octal/Quad SPI) must be avoided.
- I2S0 used for both Mic and Speaker (Simplex or Duplex? NEEDS CLARIFICATION).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- [x] **Modular Hardware**: Audio logic decoupled from app_main. Pins via Kconfig.
- [x] **Connectivity**: Web Server control integration.
- [x] **Self-Contained**: Implemented as `AudioManager` class.
- [x] **Observability**: Uses `ESP_LOGx` for debugging.

## Project Structure

### Documentation (this feature)

```text
specs/002-audio-record-play/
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
├── audio_manager.cpp       # I2S Logic & Audio Processing
├── audio_manager.h
├── wav_encoder.cpp         # WAV Header helper
├── mp3_decoder.cpp         # MP3 Decoding helper (minimp3)
└── ... (existing files)
```

**Structure Decision**: Extend existing `main/` monolithic structure. Add `AudioManager` alongside `WifiManager`.

## Complexity Tracking

> **Fill ONLY if Constitution Check has violations that must be justified**

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| None | | |
