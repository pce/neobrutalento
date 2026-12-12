// @title: audio_reactive_ecs

#pragma once
#include "components/spatial_easing.hpp"
#include "components/state_machine.hpp"
#include "render/post_pass_param_driver.hpp"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

enum class AudioBand : uint8_t {
    Rms       = 0,
    Bass      = 1,
    Mid       = 2,
    High      = 3,
    BeatPulse = 4
};

[[nodiscard]] inline float sample_audio_band(const AudioReactivitySnapshot& snap,
                                             AudioBand band) noexcept {
    switch (band) {
        case AudioBand::Bass:      return snap.bass_energy;
        case AudioBand::Mid:       return snap.mid_energy;
        case AudioBand::High:      return snap.high_energy;
        case AudioBand::BeatPulse: return snap.beat_pulse;
        case AudioBand::Rms:
        default:                   return snap.rms_level;
    }
}

/// Drives Spatial2D or SpatialTarget2D scale from a selected audio band
struct AudioScaleDriver {
    glm::vec2 base_scale{1.0f, 1.0f};
    glm::vec2 scale_boost{0.35f, 0.35f}; // Added at band value == 1.0
    AudioBand band          = AudioBand::Bass;
    float     sensitivity   = 1.0f;
    float     min_scale_mul = 0.5f;
    float     max_scale_mul = 2.5f;
    bool      preserve_aspect_sign = true;
};

/// Optional trigger/threshold rule that requests an FSM state on audio energy or beat
struct AudioFsmTrigger {
    AudioBand                band             = AudioBand::BeatPulse;
    float                    threshold        = 0.72f;
    uint32_t                 target_state     = 0u;
    std::optional<uint32_t>  required_from_state{}; // Empty = any state
    float                    min_retrigger_sec = 0.25f;
    float                    cooldown_rem_sec  = 0.0f;
};

inline void step_audio_scale_drivers(entt::registry& reg,
                                     const AudioReactivitySnapshot& audio) {
    for (auto [entity, drv] : reg.view<AudioScaleDriver>().each()) {
        const float raw = sample_audio_band(audio, drv.band) * drv.sensitivity;
        const float factor = std::clamp(raw, drv.min_scale_mul, drv.max_scale_mul);

        const float sx_sign = (drv.preserve_aspect_sign && drv.base_scale.x < 0.0f) ? -1.0f : 1.0f;
        const float sy_sign = (drv.preserve_aspect_sign && drv.base_scale.y < 0.0f) ? -1.0f : 1.0f;

        const glm::vec2 desired_scale{
            (std::abs(drv.base_scale.x) + drv.scale_boost.x * factor) * sx_sign,
            (std::abs(drv.base_scale.y) + drv.scale_boost.y * factor) * sy_sign
        };

        // Prefer SpatialTarget2D when present so step_spatial_targets_2d eases smoothly
        if (auto* tgt = reg.try_get<SpatialTarget2D>(entity)) {
            tgt->target_scale = desired_scale;
        } else if (auto* sp = reg.try_get<Spatial2D>(entity)) {
            sp->scale = desired_scale;
        }
    }
}

inline void step_audio_fsm_triggers(entt::registry& reg,
                                    const AudioReactivitySnapshot& audio,
                                    float dt) {
    const float safe_dt = std::clamp(dt, 0.0f, 0.05f);

    for (auto [entity, trig, fsm] : reg.view<AudioFsmTrigger, FsmState>().each()) {
        trig.cooldown_rem_sec = std::max(0.0f, trig.cooldown_rem_sec - safe_dt);
        if (trig.cooldown_rem_sec > 0.0f) continue;

        if (trig.required_from_state.has_value() &&
            fsm.current_state != *trig.required_from_state) {
            continue;
        }

        const float level = sample_audio_band(audio, trig.band);
        if (level >= trig.threshold && fsm.current_state != trig.target_state) {
            request_fsm_state(reg, entity, trig.target_state);
            trig.cooldown_rem_sec = trig.min_retrigger_sec;
        }
    }
}
