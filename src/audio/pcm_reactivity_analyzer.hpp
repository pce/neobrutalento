// src/audio/pcm_reactivity_analyzer.hpp
#pragma once
#include "render/post_pass_param_driver.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

struct PcmReactivityConfig {
    uint32_t sample_rate_hz     = 48000u;
    uint32_t channels           = 2u;       // 1 = mono, 2 = stereo interleaved
    float    bass_cutoff_hz     = 150.0f;  // Low-pass cutoff for kick/sub energy
    float    high_cutoff_hz     = 3200.0f; // High-pass split for crisp transients/air
    float    input_gain         = 2.5f;    // Scales normalized PCM into [0..1+] visual range
    float    beat_ratio_thresh  = 1.45f;   // Instant bass / baseline bass ratio to fire a beat
    float    beat_min_gap_sec   = 0.14f;   // Prevents double-triggering on a single kick drum
    float    beat_decay_sec     = 0.22f;   // Time for beat_pulse to decay from 1.0 -> ~0.05
    float    baseline_adapt_sec = 0.75f;   // Moving-average adaptation speed for beat detection
};

class PcmReactivityAnalyzer {
public:
    explicit PcmReactivityAnalyzer(const PcmReactivityConfig& cfg = {}) noexcept {
        configure(cfg);
    }

    void configure(const PcmReactivityConfig& cfg) noexcept {
        cfg_ = cfg;
        cfg_.sample_rate_hz = std::max(cfg_.sample_rate_hz, 8000u);
        cfg_.channels       = std::max(cfg_.channels, 1u);

        const float sr = static_cast<float>(cfg_.sample_rate_hz);
        const float two_pi = 6.28318530718f;

        // One-pole low-pass alpha: 1 - exp(-2 * pi * fc / sr)
        bass_alpha_ = 1.0f - std::exp(-two_pi * std::clamp(cfg_.bass_cutoff_hz, 20.0f, sr * 0.45f) / sr);
        high_alpha_ = 1.0f - std::exp(-two_pi * std::clamp(cfg_.high_cutoff_hz, 500.0f, sr * 0.49f) / sr);
    }

    // Feeds a PCM sample buffer (mono or interleaved stereo) and advances beat decay by `dt_sec`.
    // Safe to call even with an empty buffer (`samples.empty()`) to decay beat_pulse smoothly.
    AudioReactivitySnapshot analyze(std::span<const float> samples, float dt_sec) noexcept {
        const float safe_dt = std::clamp(dt_sec, 0.0f, 0.05f);
        beat_cooldown_rem_ = std::max(0.0f, beat_cooldown_rem_ - safe_dt);

        // Decay existing beat_pulse smoothly every frame
        if (cfg_.beat_decay_sec > 1e-4f && safe_dt > 0.0f) {
            const float decay_k = 3.0f / cfg_.beat_decay_sec; // ~95% decay over beat_decay_sec
            beat_pulse_ *= std::exp(-decay_k * safe_dt);
        }

        if (samples.empty()) {
            snapshot_.beat_pulse = beat_pulse_;
            return snapshot_;
        }

        const uint32_t ch = cfg_.channels;
        const size_t frame_count = samples.size() / ch;
        if (frame_count == 0u) {
            snapshot_.beat_pulse = beat_pulse_;
            return snapshot_;
        }

        double sum_sq_full = 0.0;
        double sum_sq_bass = 0.0;
        double sum_sq_mid  = 0.0;
        double sum_sq_high = 0.0;

        for (size_t i = 0; i < frame_count; ++i) {
            float mono = 0.0f;
            for (uint32_t c = 0; c < ch; ++c) {
                mono += samples[i * ch + c];
            }
            mono /= static_cast<float>(ch);

            // Low-pass filter -> bass band
            lp_bass_ += bass_alpha_ * (mono - lp_bass_);

            // Low-pass filter at high cutoff -> band/low-high split; (mono - lp_high) -> high band
            lp_high_ += high_alpha_ * (mono - lp_high_);
            const float high_sample = mono - lp_high_;
            const float mid_sample  = lp_high_ - lp_bass_;

            sum_sq_full += static_cast<double>(mono) * static_cast<double>(mono);
            sum_sq_bass += static_cast<double>(lp_bass_) * static_cast<double>(lp_bass_);
            sum_sq_mid  += static_cast<double>(mid_sample) * static_cast<double>(mid_sample);
            sum_sq_high += static_cast<double>(high_sample) * static_cast<double>(high_sample);
        }

        const double inv_n = 1.0 / static_cast<double>(frame_count);
        const float rms_raw  = static_cast<float>(std::sqrt(sum_sq_full * inv_n)) * cfg_.input_gain;
        const float bass_raw = static_cast<float>(std::sqrt(sum_sq_bass * inv_n)) * cfg_.input_gain * 1.4f;
        const float mid_raw  = static_cast<float>(std::sqrt(sum_sq_mid  * inv_n)) * cfg_.input_gain * 1.2f;
        const float high_raw = static_cast<float>(std::sqrt(sum_sq_high * inv_n)) * cfg_.input_gain * 1.5f;

        // Smooth band readouts slightly so shader uniforms stay lively without jitter
        const float env_alpha = (safe_dt > 0.0f) ? (1.0f - std::exp(-24.0f * safe_dt)) : 1.0f;
        snapshot_.rms_level   += env_alpha * (rms_raw  - snapshot_.rms_level);
        snapshot_.bass_energy += env_alpha * (bass_raw - snapshot_.bass_energy);
        snapshot_.mid_energy  += env_alpha * (mid_raw  - snapshot_.mid_energy);
        snapshot_.high_energy += env_alpha * (high_raw - snapshot_.high_energy);

        // Adaptive bass baseline for onset/beat detection
        const float adapt_alpha = (cfg_.baseline_adapt_sec > 1e-4f && safe_dt > 0.0f)
            ? (1.0f - std::exp(-(safe_dt / cfg_.baseline_adapt_sec) * 4.0f))
            : 0.05f;

        // Track baseline slightly faster when bass drops, slower on spikes so kicks stand out
        const float effective_adapt = (bass_raw < bass_baseline_) ? (adapt_alpha * 2.0f) : (adapt_alpha * 0.35f);
        bass_baseline_ = std::max(0.005f, bass_baseline_ + effective_adapt * (bass_raw - bass_baseline_));

        if (beat_cooldown_rem_ <= 0.0f &&
            bass_raw > 0.08f &&
            bass_raw > bass_baseline_ * cfg_.beat_ratio_thresh)
        {
            beat_pulse_ = 1.0f;
            beat_cooldown_rem_ = cfg_.beat_min_gap_sec;
        }

        snapshot_.beat_pulse = std::clamp(beat_pulse_, 0.0f, 1.0f);
        return snapshot_;
    }

    [[nodiscard]] const AudioReactivitySnapshot& current() const noexcept { return snapshot_; }

private:
    PcmReactivityConfig   cfg_{};
    float                 bass_alpha_        = 0.02f;
    float                 high_alpha_        = 0.35f;
    float                 lp_bass_           = 0.0f;
    float                 lp_high_           = 0.0f;
    float                 bass_baseline_     = 0.05f;
    float                 beat_pulse_        = 0.0f;
    float                 beat_cooldown_rem_ = 0.0f;
    AudioReactivitySnapshot snapshot_{};
};