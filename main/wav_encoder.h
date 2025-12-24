#pragma once
#include <cstdint>

struct WavHeader {
    char riff_tag[4]; // "RIFF"
    uint32_t riff_len;
    char wave_tag[4]; // "WAVE"
    char fmt_tag[4];  // "fmt "
    uint32_t fmt_len;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char data_tag[4]; // "data"
    uint32_t data_len;
};

class WavEncoder {
public:
    static void generateHeader(WavHeader* header, uint32_t sample_rate, uint16_t bits_per_sample, uint16_t channels, uint32_t data_len);
};

