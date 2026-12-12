
// @tag:  ecs 
// @desc: Backend-Agnostic FSM Component & Step Function  
// @title: ecs_bits.fsm

#pragma once
#include <entt/entt.hpp>
#include <algorithm>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

struct FsmTransitionRule {
    uint32_t from_state = 0;
    uint32_t to_state   = 0;
    // Optional guard; if nullopt/empty, transition can be triggered explicitly via request_fsm_state()
    std::function<bool(entt::registry&, entt::entity, float state_time_sec)> condition{};
    int      priority   = 0;     // Higher priority wins when multiple auto-guards match
    bool     allow_self = false; // Allow re-entering same state if true
};

struct FsmState {
    uint32_t current_state    = 0;
    uint32_t previous_state   = 0;
    float    time_in_state    = 0.0f;
    uint32_t enter_count      = 1;
    bool     just_entered     = true;  // True for the single frame immediately after entering current_state

    std::optional<uint32_t> pending_state{};
    std::vector<FsmTransitionRule> rules{};
};

using OnFsmStateChanged = std::function<void(
    entt::registry& reg,
    entt::entity entity,
    uint32_t old_state,
    uint32_t new_state
)>;

/// Queues a state change (evaluated cleanly during step_fsm)
inline bool request_fsm_state(entt::registry& reg, entt::entity entity, uint32_t next_state) {
    if (!reg.valid(entity)) return false;
    auto* fsm = reg.try_get<FsmState>(entity);
    if (!fsm) return false;
    fsm->pending_state = next_state;
    return true;
}

/// Immediately sets initial or forced state without waiting for next step
inline void force_fsm_state(FsmState& fsm, uint32_t next_state) noexcept {
    if (next_state == fsm.current_state) return;
    fsm.previous_state = fsm.current_state;
    fsm.current_state  = next_state;
    fsm.time_in_state  = 0.0f;
    fsm.enter_count   += 1u;
    fsm.just_entered   = true;
    fsm.pending_state.reset();
}

/// Steps state timers, explicit pending transitions, and highest-priority condition rules
inline void step_fsm(entt::registry& reg,
                     float dt,
                     const OnFsmStateChanged& on_changed = {}) {
    const float safe_dt = std::clamp(dt, 0.0f, 0.05f);

    for (auto [entity, fsm] : reg.view<FsmState>().each()) {
        // Clear previous frame's one-shot entry flag before evaluating this frame
        fsm.just_entered = false;
        fsm.time_in_state += safe_dt;

        /// 1. Explicit requested transition takes precedence
        if (fsm.pending_state.has_value()) {
            const uint32_t target = *fsm.pending_state;
            fsm.pending_state.reset();
            if (target != fsm.current_state) {
                const uint32_t prev = fsm.current_state;
                force_fsm_state(fsm, target);
                if (on_changed) {
                    on_changed(reg, entity, prev, fsm.current_state);
                }
                continue;
            }
        }

        /// 2. Evaluate condition-driven transition rules for current_state
        const FsmTransitionRule* best_rule = nullptr;
        for (const auto& rule : fsm.rules) {
            if (rule.from_state != fsm.current_state) continue;
            if (!rule.allow_self && rule.to_state == fsm.current_state) continue;
            if (!rule.condition) continue;

            if (rule.condition(reg, entity, fsm.time_in_state)) {
                if (!best_rule || rule.priority > best_rule->priority) {
                    best_rule = &rule;
                }
            }
        }

        if (best_rule) {
            const uint32_t prev = fsm.current_state;
            force_fsm_state(fsm, best_rule->to_state);
            if (on_changed) {
                on_changed(reg, entity, prev, fsm.current_state);
            }
        }
    }
}
