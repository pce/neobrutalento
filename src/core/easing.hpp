#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

enum class EaseKind : uint8_t {
    EaseInCubic,    // Default: Slow start, fast ending
    EaseInQuart,    // Extra slow start, snappy ending
    EaseOutCubic,   // Fast start, soft landing
    EaseInOutCubic, // Smooth S-curve
    Linear
};

namespace easing {

inline float apply(float t, EaseKind kind = EaseKind::EaseInCubic) {
    t = std::clamp(t, 0.0f, 1.0f);
    switch (kind) {
        case EaseKind::EaseInCubic:    return t * t * t;
        case EaseKind::EaseInQuart:    return t * t * t * t;
        case EaseKind::EaseOutCubic:   { float f = 1.0f - t; return 1.0f - f * f * f; }
        case EaseKind::EaseInOutCubic: return (t < 0.5f) ? (4.0f * t * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);
        case EaseKind::Linear:
        default:                       return t;
    }
}

} // namespace easing


