# Data Model: Audio I/O

## Data Structures

### 1. Audio Config (Runtime)
Managed by `AudioManager`.

| Field | Type | Description |
|-------|------|-------------|
| `state` | Enum | `IDLE`, `RECORDING`, `PLAYING` |
| `volume` | uint8 | 0-10 (Default: 5) |
| `sample_rate` | uint32 | Default 16000 |
| `bit_depth` | uint32 | Default 16 (bits) |

### 2. Audio Buffers (PSRAM)
Global static buffers (not persisted across deep sleep).

| Buffer | Size | Description |
|--------|------|-------------|
| `g_wav_buffer` | ~1MB | Stores raw PCM captured from Mic (approx 30s @ 16kHz) |
| `g_mp3_buffer` | ~1MB | Stores uploaded MP3 file for playback |
| `g_rec_len` | size_t | Actual length of recorded data |
| `g_mp3_len` | size_t | Actual length of uploaded MP3 |

## I2S Configuration (Kconfig)
Defined in `menuconfig`, mapped to macros.

| Macro | Description |
|-------|-------------|
| `CONFIG_MIC_I2S_BCK` | Microphone Bit Clock Pin |
| `CONFIG_MIC_I2S_WS` | Microphone Word Select Pin |
| `CONFIG_MIC_I2S_SD` | Microphone Data Pin |
| `CONFIG_SPK_I2S_BCK` | Speaker Bit Clock Pin |
| `CONFIG_SPK_I2S_LRCK` | Speaker Word Select Pin |
| `CONFIG_SPK_I2S_DATA` | Speaker Data Pin |

