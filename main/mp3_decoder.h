#pragma once
#include <cstdint>
#include <cstddef>

class Mp3Decoder {
public:
    Mp3Decoder();
    ~Mp3Decoder();

    // Initialize decoder
    bool init();

    // Decode a frame
    // Returns number of samples decoded (total for all channels)
    int decode(const uint8_t* mp3_data, size_t mp3_len, int* offset, int16_t* output_buffer, size_t output_size, int* sample_rate, int* channels);

private:
    void* m_decoder; // internal decoder state
};

