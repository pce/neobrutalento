// src/audio/allegro_stream_tap.hpp
#pragma once
#include "audio/pcm_spsc_ring.hpp"
#include <allegro5/allegro_audio.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

struct AllegroStreamTapConfig {
    uint32_t channels = 2u; // Match stream channel config (1 = mono, 2 = stereo)
};

// Processes a single ALLEGRO_EVENT_AUDIO_STREAM_FRAGMENT event:
// 1. Grabs the current fragment buffer from `stream`.
// 2. Converts/copies samples into `ring` lock-free (drops excess if ring is full).
// 3. Re-submits the fragment via `al_set_audio_stream_fragment` so playback continues smoothly.
// Returns number of float samples pushed into `ring`.
inline size_t consume_allegro_stream_fragment(ALLEGRO_AUDIO_STREAM* stream,
                                              PcmSpscRing& ring,
                                              const AllegroStreamTapConfig& cfg = {}) noexcept {
    if (!stream) return 0u;

    void* raw_frag = al_get_audio_stream_fragment(stream);
    if (!raw_frag) return 0u;

    const unsigned int samples_per_channel = al_get_audio_stream_length(stream);
    const uint32_t ch = std::max(cfg.channels, 1u);
    const size_t total_samples = static_cast<size_t>(samples_per_channel) * static_cast<size_t>(ch);

    size_t pushed = 0u;
    const ALLEGRO_AUDIO_DEPTH depth = al_get_audio_stream_depth(stream);

    if (depth == ALLEGRO_AUDIO_DEPTH_FLOAT32) {
        const auto* f_data = static_cast<const float*>(raw_frag);
        pushed = ring.push_samples(std::span<const float>{f_data, total_samples});
    } else if (depth == ALLEGRO_AUDIO_DEPTH_INT16) {
        // Convert int16 [-32768..32767] -> float [-1.0..1.0] sample-by-sample with zero heap allocation
        const auto* i16_data = static_cast<const int16_t*>(raw_frag);
        constexpr float kInv32768 = 1.0f / 32768.0f;
        for (size_t i = 0; i < total_samples; ++i) {
            const float sample = static_cast<float>(i16_data[i]) * kInv32768;
            if (ring.push_samples(std::span<const float>{&sample, 1u}) == 0u) {
                break; // Ring full; avoid stalling
            }
            ++pushed;
        }
    }

    // Hand the fragment buffer back to Allegro so the stream keeps playing
    al_set_audio_stream_fragment(stream, raw_frag);
    return pushed;
}