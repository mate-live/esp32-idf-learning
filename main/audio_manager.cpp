#include "audio_manager.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "wav_encoder.h"
#include "mp3_decoder.h"
#include <cstring>
#include <algorithm> // for std::min

static const char* TAG = "AudioManager";

// Global buffers in PSRAM
// 1MB buffers as per plan
#define AUDIO_BUFFER_SIZE (1024 * 1024)

static uint8_t* g_wav_buffer = nullptr;
static uint8_t* g_mp3_buffer = nullptr;
static size_t g_rec_len = 0;
static size_t g_mp3_len = 0;

AudioManager& AudioManager::getInstance() {
    static AudioManager instance;
    return instance;
}

AudioManager::AudioManager() : m_volume(5), m_isRecording(false), m_isPlaying(false), m_isLoopback(false), m_tx_handle(nullptr), m_rx_handle(nullptr), m_record_task_handle(nullptr), m_play_task_handle(nullptr), m_loopback_task_handle(nullptr) {
}

AudioManager::~AudioManager() {
    if (m_tx_handle) {
        i2s_channel_disable((i2s_chan_handle_t)m_tx_handle);
        i2s_del_channel((i2s_chan_handle_t)m_tx_handle);
    }
    if (m_rx_handle) {
        i2s_channel_disable((i2s_chan_handle_t)m_rx_handle);
        i2s_del_channel((i2s_chan_handle_t)m_rx_handle);
    }
    if (g_wav_buffer) heap_caps_free(g_wav_buffer);
    if (g_mp3_buffer) heap_caps_free(g_mp3_buffer);
}

esp_err_t AudioManager::init() {
    ESP_LOGI(TAG, "Initializing AudioManager");

    // Allocate buffers in PSRAM
    if (!g_wav_buffer) {
        g_wav_buffer = (uint8_t*)heap_caps_malloc(AUDIO_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
        if (!g_wav_buffer) {
            ESP_LOGE(TAG, "Failed to allocate WAV buffer in PSRAM");
            return ESP_ERR_NO_MEM;
        }
        ESP_LOGI(TAG, "Allocated WAV buffer in PSRAM: %d bytes", AUDIO_BUFFER_SIZE);
    }

    if (!g_mp3_buffer) {
        g_mp3_buffer = (uint8_t*)heap_caps_malloc(AUDIO_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
        if (!g_mp3_buffer) {
            ESP_LOGE(TAG, "Failed to allocate MP3 buffer in PSRAM");
            heap_caps_free(g_wav_buffer);
            g_wav_buffer = nullptr;
            return ESP_ERR_NO_MEM;
        }
        ESP_LOGI(TAG, "Allocated MP3 buffer in PSRAM: %d bytes", AUDIO_BUFFER_SIZE);
    }

    // I2S TX Channel (Speaker)
    i2s_chan_config_t tx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    esp_err_t ret = i2s_new_channel(&tx_chan_cfg, (i2s_chan_handle_t*)&m_tx_handle, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create TX I2S channel");
        return ret;
    }

    i2s_std_config_t tx_std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = (gpio_num_t)CONFIG_SPK_I2S_BCK,
            .ws = (gpio_num_t)CONFIG_SPK_I2S_LRCK,
            .dout = (gpio_num_t)CONFIG_SPK_I2S_DATA,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    
    #ifdef CONFIG_AUDIO_MCLK_ENABLE
    if (CONFIG_AUDIO_MCLK_ENABLE) {
         #ifdef CONFIG_AUDIO_I2S_MCLK
         tx_std_cfg.gpio_cfg.mclk = (gpio_num_t)CONFIG_AUDIO_I2S_MCLK;
         #endif
    }
    #endif

    ret = i2s_channel_init_std_mode((i2s_chan_handle_t)m_tx_handle, &tx_std_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init TX I2S channel");
        return ret;
    }
    
    // I2S RX Channel (Mic)
    i2s_chan_config_t rx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    ret = i2s_new_channel(&rx_chan_cfg, NULL, (i2s_chan_handle_t*)&m_rx_handle);
    if (ret != ESP_OK) {
         ESP_LOGE(TAG, "Failed to create RX I2S channel");
         return ret;
    }

    i2s_std_config_t rx_std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = (gpio_num_t)CONFIG_MIC_I2S_BCK,
            .ws = (gpio_num_t)CONFIG_MIC_I2S_WS,
            .dout = I2S_GPIO_UNUSED,
            .din = (gpio_num_t)CONFIG_MIC_I2S_SD,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    
    ret = i2s_channel_init_std_mode((i2s_chan_handle_t)m_rx_handle, &rx_std_cfg);
    if (ret != ESP_OK) {
         ESP_LOGE(TAG, "Failed to init RX I2S channel");
         return ret;
    }

    ESP_LOGI(TAG, "AudioManager initialized successfully");
    return ESP_OK;
}

void AudioManager::recordTask(void* param) {
    AudioManager* manager = (AudioManager*)param;
    uint8_t* buffer = g_wav_buffer;
    size_t buffer_size = AUDIO_BUFFER_SIZE;
    size_t header_size = sizeof(WavHeader);
    
    // Start recording after header space
    size_t current_offset = header_size;
    
    // Enable I2S RX
    if (i2s_channel_enable((i2s_chan_handle_t)manager->m_rx_handle) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable RX channel");
        manager->m_isRecording = false;
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Recording started");

    size_t bytes_read = 0;
    // Temporary buffer for reading chunk
    size_t chunk_size = 1024;
    uint8_t* chunk_buf = (uint8_t*)heap_caps_malloc(chunk_size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!chunk_buf) {
        ESP_LOGE(TAG, "Failed to allocate chunk buffer");
        i2s_channel_disable((i2s_chan_handle_t)manager->m_rx_handle);
        manager->m_isRecording = false;
        vTaskDelete(NULL);
        return;
    }
    
    while (manager->m_isRecording) {
        if (current_offset + chunk_size > buffer_size) {
            ESP_LOGW(TAG, "Buffer full, stopping recording");
            break;
        }

        if (i2s_channel_read((i2s_chan_handle_t)manager->m_rx_handle, chunk_buf, chunk_size, &bytes_read, pdMS_TO_TICKS(100)) == ESP_OK) {
            if (bytes_read > 0) {
                memcpy(buffer + current_offset, chunk_buf, bytes_read);
                current_offset += bytes_read;
            }
        }
    }
    
    free(chunk_buf);
    
    // Disable I2S RX
    i2s_channel_disable((i2s_chan_handle_t)manager->m_rx_handle);
    
    // Write WAV Header
    WavHeader header;
    uint32_t data_len = current_offset - header_size;
    WavEncoder::generateHeader(&header, 16000, 16, 1, data_len);
    memcpy(buffer, &header, header_size);
    
    g_rec_len = current_offset;
    manager->m_isRecording = false;
    manager->m_record_task_handle = nullptr;
    
    ESP_LOGI(TAG, "Recording finished. Size: %d bytes", g_rec_len);
    
    vTaskDelete(NULL);
}

esp_err_t AudioManager::startRecording() {
    ESP_LOGI(TAG, "startRecording");
    if (!g_wav_buffer) return ESP_ERR_INVALID_STATE;
    if (m_isRecording) {
        ESP_LOGW(TAG, "Already recording");
        return ESP_OK;
    }
    
    m_isRecording = true;
    xTaskCreate(recordTaskTrampoline, "record_task", 4096, this, 5, (TaskHandle_t*)&m_record_task_handle);
    return ESP_OK;
}

void AudioManager::playTask(void* param) {
    AudioManager* manager = (AudioManager*)param;
    size_t bytes_written = 0;
    
    // Enable I2S TX
    if (i2s_channel_enable((i2s_chan_handle_t)manager->m_tx_handle) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable TX channel");
        manager->m_isPlaying = false;
        vTaskDelete(NULL);
        return;
    }

    if (manager->m_playbackType == PLAY_WAV) {
        // Skip header (44 bytes)
        size_t offset = sizeof(WavHeader);
        size_t len = g_rec_len;
        if (len <= offset) {
            ESP_LOGW(TAG, "WAV data too short");
        } else {
            uint8_t* ptr = g_wav_buffer + offset;
            size_t remaining = len - offset;
            size_t chunk_size = 1024;
            int16_t* pcm_buf = (int16_t*)heap_caps_malloc(chunk_size, MALLOC_CAP_INTERNAL);
            
            while (manager->m_isPlaying && remaining > 0) {
                size_t to_send = std::min(remaining, chunk_size);
                
                // Software Gain
                int16_t* src = (int16_t*)ptr;
                size_t samples = to_send / 2;
                float volume_scale = manager->m_volume / 10.0f;
                
                for (size_t i = 0; i < samples; i++) {
                    pcm_buf[i] = (int16_t)(src[i] * volume_scale);
                }
                
                if (i2s_channel_write((i2s_chan_handle_t)manager->m_tx_handle, pcm_buf, to_send, &bytes_written, pdMS_TO_TICKS(100)) != ESP_OK) {
                    break;
                }
                
                ptr += to_send;
                remaining -= to_send;
            }
            free(pcm_buf);
        }
    } else if (manager->m_playbackType == PLAY_MP3) {
        Mp3Decoder decoder;
        if (!decoder.init()) {
            ESP_LOGE(TAG, "Failed to init MP3 decoder");
        } else {
            int offset = 0;
            int16_t pcm_buf[MINIMP3_MAX_SAMPLES_PER_FRAME];
            int sample_rate, channels;
            
            while (manager->m_isPlaying && offset < g_mp3_len) {
                int samples = decoder.decode(g_mp3_buffer, g_mp3_len, &offset, pcm_buf, sizeof(pcm_buf), &sample_rate, &channels);
                
                if (samples > 0) {
                     // Software Gain
                    float volume_scale = manager->m_volume / 10.0f;
                    for (int i = 0; i < samples; i++) {
                        pcm_buf[i] = (int16_t)(pcm_buf[i] * volume_scale);
                    }

                    size_t bytes_to_write = samples * 2;
                    if (i2s_channel_write((i2s_chan_handle_t)manager->m_tx_handle, pcm_buf, bytes_to_write, &bytes_written, pdMS_TO_TICKS(100)) != ESP_OK) {
                        break;
                    }
                } else {
                    break;
                }
            }
        }
    }

    // Disable I2S TX
    i2s_channel_disable((i2s_chan_handle_t)manager->m_tx_handle);
    manager->m_isPlaying = false;
    manager->m_play_task_handle = nullptr;
    ESP_LOGI(TAG, "Playback finished");
    vTaskDelete(NULL);
}

esp_err_t AudioManager::playWav(const uint8_t* data, size_t len) {
    ESP_LOGI(TAG, "playWav");
    if (!g_wav_buffer || g_rec_len == 0) {
        ESP_LOGW(TAG, "No WAV data to play");
        return ESP_ERR_INVALID_STATE;
    }
    
    if (m_isPlaying) {
        ESP_LOGW(TAG, "Already playing");
        return ESP_OK;
    }
    
    m_playbackType = PLAY_WAV;
    m_isPlaying = true;
    xTaskCreate(playTaskTrampoline, "play_task", 8192, this, 5, (TaskHandle_t*)&m_play_task_handle);
    return ESP_OK;
}

esp_err_t AudioManager::playMp3(const uint8_t* data, size_t len) {
    ESP_LOGI(TAG, "playMp3");
    if (!g_mp3_buffer || g_mp3_len == 0) {
         ESP_LOGW(TAG, "No MP3 data to play");
         return ESP_ERR_INVALID_STATE;
    }

    if (m_isPlaying) {
        ESP_LOGW(TAG, "Already playing");
        return ESP_OK;
    }
    
    m_playbackType = PLAY_MP3;
    m_isPlaying = true;
    xTaskCreate(playTaskTrampoline, "play_task", 8192, this, 5, (TaskHandle_t*)&m_play_task_handle);
    return ESP_OK;
}

esp_err_t AudioManager::stopPlayback() {
    ESP_LOGI(TAG, "stopPlayback");
    m_isPlaying = false;
    return ESP_OK;
}

bool AudioManager::isPlaying() const {
    return m_isPlaying;
}

void AudioManager::setVolume(uint8_t volume) {
    if (volume > 10) volume = 10;
    m_volume = volume;
    ESP_LOGI(TAG, "Volume set to %d", m_volume);
}

uint8_t AudioManager::getVolume() const {
    return m_volume;
}

esp_err_t AudioManager::startLoopback() {
    ESP_LOGI(TAG, "startLoopback");
    if (m_isLoopback) return ESP_OK;
    m_isLoopback = true;
    xTaskCreate(loopbackTaskTrampoline, "loopback_task", 4096, this, 5, (TaskHandle_t*)&m_loopback_task_handle);
    return ESP_OK;
}

void AudioManager::loopbackTask(void* param) {
    AudioManager* manager = (AudioManager*)param;
    
    // Enable both
    if (i2s_channel_enable((i2s_chan_handle_t)manager->m_rx_handle) != ESP_OK) {
         manager->m_isLoopback = false;
         vTaskDelete(NULL);
         return;
    }
    if (i2s_channel_enable((i2s_chan_handle_t)manager->m_tx_handle) != ESP_OK) {
         i2s_channel_disable((i2s_chan_handle_t)manager->m_rx_handle);
         manager->m_isLoopback = false;
         vTaskDelete(NULL);
         return;
    }
    
    size_t chunk_size = 1024;
    int16_t* buf = (int16_t*)heap_caps_malloc(chunk_size, MALLOC_CAP_INTERNAL);
    if (!buf) {
        manager->m_isLoopback = false;
        vTaskDelete(NULL);
        return;
    }

    size_t bytes_read = 0, bytes_written = 0;
    
    while (manager->m_isLoopback) {
        if (i2s_channel_read((i2s_chan_handle_t)manager->m_rx_handle, buf, chunk_size, &bytes_read, pdMS_TO_TICKS(100)) == ESP_OK) {
            if (bytes_read > 0) {
                 // Volume gain
                 float volume_scale = manager->m_volume / 10.0f;
                 for (size_t i=0; i < bytes_read/2; i++) {
                     buf[i] = (int16_t)(buf[i] * volume_scale);
                 }
                 i2s_channel_write((i2s_chan_handle_t)manager->m_tx_handle, buf, bytes_read, &bytes_written, pdMS_TO_TICKS(100));
            }
        }
    }
    
    free(buf);
    i2s_channel_disable((i2s_chan_handle_t)manager->m_rx_handle);
    i2s_channel_disable((i2s_chan_handle_t)manager->m_tx_handle);
    manager->m_loopback_task_handle = nullptr;
    vTaskDelete(NULL);
}

esp_err_t AudioManager::stopLoopback() {
    ESP_LOGI(TAG, "stopLoopback");
    m_isLoopback = false;
    return ESP_OK;
}

uint8_t* AudioManager::getMp3Buffer() {
    return g_mp3_buffer;
}

size_t AudioManager::getMp3BufferSize() const {
    return AUDIO_BUFFER_SIZE;
}

void AudioManager::setMp3DataSize(size_t len) {
    g_mp3_len = len;
}
