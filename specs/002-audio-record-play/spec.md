# Feature Specification: Audio Recording & Playback

**Feature Branch**: `002-audio-record-play`
**Created**: 2025-12-25
**Status**: Draft
**Input**: User description: "将扬声器和麦克风接入到 esp32 -s3 上，实现录音和播放音频的功能。为后续语音识别，执行 AI 指令做准备。"

## User Scenarios & Testing

### User Story 1 - Audio Recording (Microphone Input) (Priority: P1)

As a developer/user, I want to capture audio from the connected microphone, so that I can verify the input signal quality for future voice recognition.

**Why this priority**: Essential input capability for AI features.

**Independent Test**: Record audio to internal memory/SD card and analyze raw data or play it back.
- **Given** the device is powered and microphone is connected
- **When** I trigger the "Record" command (e.g., via button or BLE/Console)
- **Then** the device should capture audio data for a set duration (e.g., 5 seconds)
- **And** the logs should show audio buffer statistics (RMS/Volume levels) indicating sound is detected (not silence)

---

### User Story 2 - Audio Playback (Speaker Output) (Priority: P2)

As a developer/user, I want to play audio files through the connected speaker, so that the device can provide auditory feedback or responses.

**Why this priority**: Essential output capability for AI responses.

**Independent Test**: Play a test tone or stored WAV file.
- **Given** the device is powered and speaker is connected
- **When** I trigger the "Play" command (e.g., via button or BLE/Console)
- **Then** I should clearly hear the test sound from the speaker
- **And** the audio should be glitch-free without stuttering

---

### User Story 3 - Audio Loopback Test (Priority: P3)

As a developer, I want to record audio and immediately play it back, so that I can verify the full audio pipeline latency and quality simultaneously.

**Why this priority**: Validates full hardware chain integration.

**Independent Test**: Speak into mic and hear it from speaker.
- **Given** I am holding the device
- **When** I activate "Loopback Mode"
- **And** I speak "Hello ESP32" into the microphone
- **Then** I should hear "Hello ESP32" from the speaker with minimal delay (< 500ms)

### Edge Cases

- **No Hardware**: If Mic/Speaker is disconnected, initialization should fail gracefully with a log error, not crash.
- **Buffer Overflow**: If internal RAM is full during recording, the device should stop recording or overwrite old data (circular buffer) and notify.
- **Format Mismatch**: If playback file format is unsupported (e.g., 44.1kHz MP3), device should log error and not attempt to play garbage noise.
- **Zero Volume**: Playback at volume 0 should result in no sound but normal operation state.

## Requirements

### Functional Requirements

- **FR-001**: Device MUST interface with an I2S Microphone via I2S0 (Standard I2S Philips or PDM).
- **FR-002**: Device MUST interface with an I2S Amplifier/Speaker via I2S0 (or I2S1 if separate bus needed).
- **FR-003**: System MUST support standard audio format: 16-bit PCM, 16kHz sample rate (optimal for speech AI).
- **FR-004**: Device MUST provide a mechanism to Start/Stop recording.
- **FR-005**: Device MUST provide a mechanism to Start/Stop playback of stored raw/wav data.
- **FR-006**: Audio pipeline MUST handle buffering to prevent underruns/overruns during basic record/play.
- **FR-007**: Device MUST support volume control for the speaker output.

### Key Entities

- **Audio Pipeline**: The software chain handling I2S Read -> Process -> I2S Write.
- **Audio Buffer**: RAM allocated for temporary storage of audio frames.
- **Volume**: Integer value (0-100) controlling output gain.

## Success Criteria

### Measurable Outcomes

- **SC-001**: Recording captures clear speech (verifiable by human listening or SNR > 20dB) at 1M distance.
- **SC-002**: Playback volume is sufficient to be heard clearly in a quiet room at 1M distance.
- **SC-003**: Audio loopback latency is under 200ms (perceivable but not disruptive for testing).
- **SC-004**: No system crashes or watchdog resets during 1 hour of continuous record/play loop.

## Assumptions

- Hardware connections (I2S pins) are correctly wired to ESP32-S3.
- Sufficient internal RAM/Flash is available for short audio clips (e.g., 5-10 seconds) without needing external SD Card for MVP.
- "AI Instructions" are out of scope for *this* specific feature branch (focus is purely on Audio I/O driver layer).
- Standard ESP-IDF I2S driver is sufficient (no need for complex third-party audio frameworks for basic PCM).
