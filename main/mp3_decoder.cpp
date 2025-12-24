#include "mp3_decoder.h"
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

#include <cstdlib>
#include <cstring>

Mp3Decoder::Mp3Decoder() {
    m_decoder = malloc(sizeof(mp3dec_t));
    if (m_decoder) {
        mp3dec_init((mp3dec_t*)m_decoder);
    }
}

Mp3Decoder::~Mp3Decoder() {
    if (m_decoder) free(m_decoder);
}

bool Mp3Decoder::init() {
    return m_decoder != nullptr;
}

int Mp3Decoder::decode(const uint8_t* mp3_data, size_t mp3_len, int* offset, int16_t* output_buffer, size_t output_size, int* sample_rate, int* channels) {
    if (!m_decoder || *offset >= mp3_len) return 0;

    mp3dec_frame_info_t info;
    // Check if we have enough data left
    if (mp3_len - *offset < 10 && mp3_len - *offset > 0) {
        // Not enough data for a frame
        return 0;
    }

    int samples = mp3dec_decode_frame((mp3dec_t*)m_decoder, mp3_data + *offset, mp3_len - *offset, output_buffer, &info);
    
    *offset += info.frame_bytes;
    *sample_rate = info.hz;
    *channels = info.channels;

    if (samples > 0 && info.frame_bytes > 0) {
        return samples * info.channels; // Return total samples (L+R)
    }
    return 0;
}

