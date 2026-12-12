// src/render/post_pass_param_driver.hpp
#pragma once
#include "render/pipeline.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <unordered_map>

// Backend-agnostic audio envelope snapshot (fed from Allegro audio mixer, FMOD/miniaudio, or SDL audio)
struct AudioReactivitySnapshot {
    float rms_level    = 0.0f; // [0.0 .. 1.0+] overall loudness
    float bass_energy  = 0.0f; // [0.0 .. 1.0+] low-frequency punch (kick/sub)
    float mid_energy   = 0.0f; // [0.0 .. 1.0+] midrange presence
    float high_energy  = 0.0f; // [0.0 .. 1.0+] transients / air
    float beat_pulse   = 0.0f; // [0.0 .. 1.0] decaying beat trigger
};

// UI-controlled values keyed by shader uniform name (e.g. from sliders, knobs, or neobrutalist HUD)
struct UiShaderControlState {
    std::unordered_map<std::string_view, float> values{};
    float audio_reactivity_mix = 1.0f; // Master scale [0.0 .. 2.0] for audio-driven modulation

    void set(std::string_view param_name, float value) {
        values[param_name] = value;
    }

    [[nodiscard]] float get_or(std::string_view param_name, float fallback) const noexcept {
        const auto it = values.find(param_name);
        return (it != values.end()) ? it->second : fallback;
    }
};

enum class AudioModSource : uint8_t {
    None       = 0,
    Rms        = 1,
    Bass       = 2,
    Mid        = 3,
    High       = 4,
    BeatPulse  = 5
};

// Describes how a single shader uniform combines UI control + audio reactivity
struct DynamicParamRule {
    std::string_view pass_id{};
    std::string_view param_name{};

    float          base_value     = 0.0f;
    AudioModSource audio_source   = AudioModSource::None;
    float          audio_weight   = 0.0f;  // Added as: audio_signal * audio_weight * ui.audio_reactivity_mix
    float          min_value      = -1e6f;
    float          max_value      =  1e6f;
    float          smoothing_rate = 18.0f; // Exponential smoothing speed (0 = instant)
};

class PostPassParamDriver {
public:
    void add_rule(DynamicParamRule rule) {
        rules_.push_back(std::move(rule));
    }

    void clear_rules() noexcept {
        rules_.clear();
        smoothed_values_.clear();
    }

    // Updates matching PostPass::params in place before RenderPipeline::execute(...)
    void update(RenderPipeline& pipeline,
                const AudioReactivitySnapshot& audio,
                const UiShaderControlState& ui,
                float dt) {
        const float safe_dt = std::clamp(dt, 0.0f, 0.05f);

        for (const auto& rule : rules_) {
            PostPass* target_pass = find_pass(pipeline, rule.pass_id);
            if (!target_pass) continue;

            ShaderParam* target_param = find_param(*target_pass, rule.param_name);
            if (!target_param) continue;

            // 1. Start from UI override if present, otherwise rule base_value
            const float base = ui.get_or(rule.param_name, rule.base_value);

            // 2. Modulate with selected audio feature
            const float audio_sig = sample_audio(audio, rule.audio_source);
            const float modulated = base + (audio_sig * rule.audio_weight * ui.audio_reactivity_mix);
            const float clamped = std::clamp(modulated, rule.min_value, rule.max_value);

            // 3. Smooth toward target value without per-frame allocations
            const uint64_t key = make_param_key(rule.pass_id, rule.param_name);
            auto [it, inserted] = smoothed_values_.emplace(key, clamped);
            if (!inserted) {
                if (rule.smoothing_rate > 0.0f && safe_dt > 0.0f) {
                    const float alpha = 1.0f - std::exp(-rule.smoothing_rate * safe_dt);
                    it->second += (clamped - it->second) * alpha;
                } else {
                    it->second = clamped;
                }
            }

            target_param->value = it->second;
        }
    }

private:
    static PostPass* find_pass(RenderPipeline& pipeline, std::string_view pass_id) noexcept {
        for (auto& pass : pipeline.post_passes) {
            if (pass.id == pass_id) return &pass;
        }
        return nullptr;
    }

    static ShaderParam* find_param(PostPass& pass, std::string_view name) noexcept {
        for (auto& p : pass.params) {
            if (p.name == name) return &p;
        }
        return nullptr;
    }

    static float sample_audio(const AudioReactivitySnapshot& a, AudioModSource src) noexcept {
        switch (src) {
            case AudioModSource::Rms:       return a.rms_level;
            case AudioModSource::Bass:      return a.bass_energy;
            case AudioModSource::Mid:       return a.mid_energy;
            case AudioModSource::High:      return a.high_energy;
            case AudioModSource::BeatPulse: return a.beat_pulse;
            case AudioModSource::None:
            default:                        return 0.0f;
        }
    }

    // FNV-1a 64-bit key combining pass_id + param_name
    static uint64_t make_param_key(std::string_view pass_id, std::string_view param_name) noexcept {
        uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : pass_id) {
            h ^= static_cast<uint64_t>(c);
            h *= 1099511628211ULL;
        }
        h ^= 0xFFULL;
        h *= 1099511628211ULL;
        for (unsigned char c : param_name) {
            h ^= static_cast<uint64_t>(c);
            h *= 1099511628211ULL;
        }
        return h;
    }

    std::vector<DynamicParamRule>           rules_;
    std::unordered_map<uint64_t, float>     smoothed_values_;
};