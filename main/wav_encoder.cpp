#include "wav_encoder.h"
#include <cstring>

void WavEncoder::generateHeader(WavHeader* header, uint32_t sample_rate, uint16_t bits_per_sample, uint16_t channels, uint32_t data_len) {
    memcpy(header->riff_tag, "RIFF", 4);
    header->riff_len = data_len + 36;
    memcpy(header->wave_tag, "WAVE", 4);
    memcpy(header->fmt_tag, "fmt ", 4);
    header->fmt_len = 16;
    header->audio_format = 1; // PCM
    header->num_channels = channels;
    header->sample_rate = sample_rate;
    header->byte_rate = sample_rate * channels * (bits_per_sample / 8);
    header->block_align = channels * (bits_per_sample / 8);
    header->bits_per_sample = bits_per_sample;
    memcpy(header->data_tag, "data", 4);
    header->data_len = data_len;
}

