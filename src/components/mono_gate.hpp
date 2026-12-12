// src/ecs_bits/mono_gate.hpp
#pragma once
#include <entt/entt.hpp>
#include <algorithm>
#include <string>
#include <unordered_map>

struct MonoChannelGate {
    std::unordered_map<std::string, float> busy_remaining_sec;
    std::unordered_map<std::string, size_t> last_variant_idx;
};

inline void tick_mono_gates(entt::registry& reg, float dt) {
    const float safe_dt = std::clamp(dt, 0.0f, 0.05f);
    for (auto [_, gate] : reg.view<MonoChannelGate>().each()) {
        for (auto& [_, rem] : gate.busy_remaining_sec) {
            rem = std::max(0.0f, rem - safe_dt);
        }
    }
}

// Returns true if channel is free; if so, locks it for `lock_duration_sec` and returns next non-repeating index
inline bool try_acquire_mono_slot(entt::registry& reg,
                                  entt::entity owner,
                                  const std::string& channel,
                                  size_t variant_count,
                                  float lock_duration_sec,
                                  size_t random_seed_pick,
                                  size_t& out_variant_idx) {
    if (variant_count == 0 || !reg.valid(owner)) return false;
    auto& gate = reg.get_or_emplace<MonoChannelGate>(owner);

    float& rem = gate.busy_remaining_sec[channel];
    if (rem > 0.0f) {
        return false; // Already active on this mono channel
    }

    size_t chosen = random_seed_pick % variant_count;
    if (variant_count > 1) {
        auto it = gate.last_variant_idx.find(channel);
        if (it != gate.last_variant_idx.end() && it->second == chosen) {
            chosen = (chosen + 1) % variant_count;
        }
    }

    gate.last_variant_idx[channel] = chosen;
    rem = std::max(lock_duration_sec, 0.01f);
    out_variant_idx = chosen;
    return true;
}