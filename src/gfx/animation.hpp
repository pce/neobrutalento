#pragma once
#include <entt/entt.hpp>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "core/easing.hpp"

enum class AnimState : uint8_t {
    Idle = 0,
    JumpUp,
    JumpDown,
    Fall,
    Land,
    Bounce,
    Hit,
    Dead,
    Sway,
    Attack,
    FadeIn,
    FadeOut
};

struct AnimCompletedEvent {
    entt::entity entity = entt::null;
    AnimState state = AnimState::Idle;
};

struct Animator {
    AnimState current = AnimState::Idle;
    AnimState previous = AnimState::Idle;

    float elapsed = 0.0f;
    float duration = 0.35f;
    float blend_elapsed = 0.0f;
    float blend_duration = 0.1f;

    float raw_progress = 0.0f;
    float eased_value = 0.0f;
    float blend_weight = 1.0f;

    EaseKind ease = EaseKind::EaseInCubic; // Default: slow start, fast ending
    uint8_t priority = 0;
    bool loop = true;
    bool completed = false;
};

namespace anim {

inline void play(Animator& a, AnimState next, float duration = 0.35f,
                 bool loop = false, uint8_t priority = 0,
                 EaseKind ease = EaseKind::EaseInCubic, float blend_time = 0.08f) {
    if (a.current == next && a.loop) return;
    if (!a.completed && priority < a.priority) return;

    a.previous = a.current;
    a.current = next;
    a.elapsed = 0.0f;
    a.duration = (duration > 0.0001f) ? duration : 0.0001f;
    a.blend_elapsed = 0.0f;
    a.blend_duration = blend_time;
    a.raw_progress = 0.0f;
    a.eased_value = 0.0f;
    a.ease = ease;
    a.priority = priority;
    a.loop = loop;
    a.completed = false;
}

inline void update(entt::registry& registry, entt::dispatcher& dispatcher, float dt) {
    auto view = registry.view<Animator>();
    for (auto [entity, a] : view.each()) {
        if (a.blend_duration > 0.0f && a.blend_elapsed < a.blend_duration) {
            a.blend_elapsed = std::min(a.blend_elapsed + dt, a.blend_duration);
            a.blend_weight = easing::apply(a.blend_elapsed / a.blend_duration, a.ease);
        } else {
            a.blend_weight = 1.0f;
        }

        if (a.completed && !a.loop) continue;

        a.elapsed += dt;
        if (a.elapsed >= a.duration) {
            if (a.loop) {
                a.elapsed = std::fmod(a.elapsed, a.duration);
            } else {
                a.elapsed = a.duration;
                a.completed = true;
                a.priority = 0;
                dispatcher.trigger(AnimCompletedEvent{ entity, a.current });
            }
        }

        a.raw_progress = std::clamp(a.elapsed / a.duration, 0.0f, 1.0f);
        a.eased_value = easing::apply(a.raw_progress, a.ease);
    }
}

} // namespace anim
