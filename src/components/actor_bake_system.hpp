// @title actor bake
// @tag entt 
// @desc


#pragma once
#include "components/composable_actor.hpp"
#include "components/state_machine.hpp"
#include <functional>

using ActorBakeHandler = std::function<BakeStatus(
    entt::registry& reg,
    entt::entity entity,
    const ActorRenderSource& source,
    std::string& out_detail
)>;

// 1. Syncs FsmState::current_state -> ActorRenderSource::input automatically
inline void sync_actor_visual_states(entt::registry& reg) {
    auto view = reg.view<const FsmState, ActorVisualStateMap, ActorRenderSource>();
    for (auto [e, fsm, map, src] : view.each()) {
        if (fsm.current_state == map.active_state && !fsm.just_entered) continue;

        map.active_state = fsm.current_state;
        auto it = map.state_inputs.find(fsm.current_state);
        if (it != map.state_inputs.end()) {
            src.input = it->second;
            src.dirty = true;
        }
    }
}

// 2. Advances VideoFrameSource playback clock and marks dirty when a new frame is needed
inline void step_video_visual_sources(entt::registry& reg, float dt) {
    for (auto [e, src] : reg.view<ActorRenderSource>().each()) {
        if (auto* vid = std::get_if<VideoFrameSource>(&src.input)) {
            if (!vid->playing) continue;
            vid->playback_time_sec += std::max(dt, 0.0f);
            src.dirty = true;
        }
    }
}

// 3. Dispatches dirty ActorRenderSource components to the active backend baker
inline void process_actor_bake_requests(entt::registry& reg, const ActorBakeHandler& baker) {
    if (!baker) return;

    for (auto [e, src] : reg.view<ActorRenderSource>().each()) {
        if (!src.dirty) continue;

        auto& bake_state = reg.get_or_emplace<ActorBakeState>(e);
        bake_state.status = BakeStatus::Pending;

        std::string detail;
        const BakeStatus result = baker(reg, e, src, detail);
        bake_state.status        = result;
        bake_state.status_detail = std::move(detail);

        if (result == BakeStatus::Ready || result == BakeStatus::Unsupported || result == BakeStatus::Failed) {
            src.dirty = false;
            bake_state.revision += 1u;
        }
    }
}
