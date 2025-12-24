#pragma once

#include <cstdint>
#include <cstddef>
#include "esp_err.h"

class AudioManager {
public:
    static AudioManager& getInstance();

    esp_err_t init();
    
    // Recording
    esp_err_t startRecording();
    esp_err_t stopRecording();
    bool isRecording() const;
    size_t getRecordedDataSize() const;
    const uint8_t* getRecordedData() const;

    // Playback
    esp_err_t playWav(const uint8_t* data, size_t len);
    esp_err_t playMp3(const uint8_t* data, size_t len);
    esp_err_t stopPlayback();
    bool isPlaying() const;

    // Volume
    void setVolume(uint8_t volume); // 0-10
    uint8_t getVolume() const;

    // Loopback
    esp_err_t startLoopback();
    esp_err_t stopLoopback();
    
    // Data Access (for Upload)
    uint8_t* getMp3Buffer();
    size_t getMp3BufferSize() const;
    void setMp3DataSize(size_t len);

private:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void recordTask(void* param);
    static void recordTaskTrampoline(void* param) {
        ((AudioManager*)param)->recordTask(param);
    }
    
    void playTask(void* param);
    static void playTaskTrampoline(void* param) {
        ((AudioManager*)param)->playTask(param);
    }

    void loopbackTask(void* param);
    static void loopbackTaskTrampoline(void* param) {
        ((AudioManager*)param)->loopbackTask(param);
    }

    uint8_t m_volume;
    bool m_isRecording;
    bool m_isPlaying;
    bool m_isLoopback;
    
    enum PlaybackType {
        PLAY_WAV,
        PLAY_MP3
    } m_playbackType;

    void* m_tx_handle;
    void* m_rx_handle;
    void* m_record_task_handle; // TaskHandle_t
    void* m_play_task_handle;   // TaskHandle_t
    void* m_loopback_task_handle; // TaskHandle_t
};

