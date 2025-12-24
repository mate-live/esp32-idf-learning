---
description: "Task list for Audio Recording & Playback feature"
---

# Tasks: Audio Recording & Playback

**Input**: Design documents from `/specs/002-audio-record-play/`
**Prerequisites**: plan.md, spec.md, data-model.md, contracts/, research.md

**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization, dependency management, and configuration.

- [x] T036 Update `idf_component.yml` to include `minimp3` or copy library to `components/minimp3`
- [x] T037 [P] Update `main/Kconfig.projbuild` with I2S Pin definitions (BCK, WS, SD, MCLK, etc.)
- [x] T038 [P] Update `sdkconfig.defaults` to enable PSRAM (SPIRAM) support
- [x] T039 Create `AudioManager` class skeleton in `main/audio_manager.h` and `main/audio_manager.cpp`
- [x] T040 Create global audio buffers in PSRAM (`g_wav_buffer`, `g_mp3_buffer`)

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core I/O drivers and memory management.

- [x] T041 Implement `AudioManager::init()` to configure I2S driver (Standard Mode, Duplex/Simplex)
- [x] T042 Implement `WavEncoder` helper class for generating WAV headers
- [x] T043 Implement `Mp3Decoder` helper class wrapping `minimp3`
- [x] T044 Implement `AudioManager::setVolume(uint8_t)` with software gain logic

## Phase 3: User Story 1 - Audio Recording (Microphone Input) (Priority: P1)

**Goal**: Capture audio from I2S Mic to PSRAM.

**Independent Test**: Record and check logs for non-zero RMS.

### Implementation for User Story 1

- [x] T045 [US1] Implement `AudioManager::startRecording()` to read I2S -> PSRAM
- [x] T046 [US1] Implement `AudioManager::stopRecording()` to finalize WAV header
- [x] T047 [US1] Expose Record Control via Web API `POST /api/record`
- [x] T048 [US1] Expose Download via Web API `GET /api/download/wav`

**Checkpoint**: Can record and download a WAV file.

---

## Phase 4: User Story 2 - Audio Playback (Speaker Output) (Priority: P2)

**Goal**: Play WAV/MP3 from PSRAM to I2S Speaker.

**Independent Test**: Upload MP3 and play it.

### Implementation for User Story 2

- [x] T049 [US2] Implement `AudioManager::playWav()` to write PSRAM -> I2S
- [x] T050 [US2] Implement `AudioManager::playMp3()` using `Mp3Decoder` -> I2S
- [x] T051 [US2] Expose Upload via Web API `POST /api/upload/mp3`
- [x] T052 [US2] Expose Play Control via Web API `POST /api/play`
- [x] T053 [US2] Expose Volume Control via Web API `POST /api/volume`

**Checkpoint**: Can upload and play MP3/WAV files.

---

## Phase 5: User Story 3 - Audio Loopback Test (Priority: P3)

**Goal**: Record and play simultaneously (or sequentially) for testing.

**Independent Test**: Speak and hear echo.

### Implementation for User Story 3

- [x] T054 [US3] Implement `AudioManager::startLoopback()` (Read I2S -> Write I2S directly)
- [x] T055 [US3] Add "Loopback" option to Web Interface or Console Command

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Reliability and User Experience.

- [x] T056 [P] Update `README.md` with Audio Pinout and Usage
- [x] T057 Add buffer overflow protection (circular buffer or auto-stop)
- [x] T058 Implement handling for MCLK enable/disable (for PCM5102 vs MAX98357)

## Dependencies & Execution Order

1. **Setup & Foundational** (T036-T044) must complete first.
2. **User Story 1** (Recording) can be built independently.
3. **User Story 2** (Playback) depends on Foundational (MP3 Decoder).
4. **User Story 3** (Loopback) depends on I2S driver working for both RX and TX.

## Implementation Strategy

1. **MVP**: Recording (US1) -> Playback (US2).
2. **Enhanced**: Loopback (US3) + Web UI Polish.

