// src/audio/fx_audio_bus.cpp
#include "audio/fx_audio_bus.hpp"
#include <algorithm>

void FxAudioBus::tick(float dt) noexcept {
    const float safe_dt = std::max(dt, 0.0f);
    for (auto& [_, state] : channels_) {
        if (state.cooldown_remaining > 0.0f) {
            state.cooldown_remaining = std::max(0.0f, state.cooldown_remaining - safe_dt);
        }
    }
}

bool FxAudioBus::emit(const FxPlayRequest& req) {
    if (!backend_ || req.channel.empty() || req.candidate_uris.empty()) {
        return false;
    }

    ChannelState& ch = channels_[req.channel];
    if (ch.cooldown_remaining > 0.0f) {
        return false;
    }

    if (req.mono_non_overlapping && backend_->is_channel_playing(req.channel)) {
        if (!req.retrigger_replaces) {
            return false;
        }
    }

    size_t idx = 0;
    if (req.candidate_uris.size() == 1) {
        idx = 0;
    } else {
        std::uniform_int_distribution<size_t> dist(0, req.candidate_uris.size() - 1);
        idx = dist(rng_);
        if (idx == ch.last_picked_index) {
            idx = (idx + 1) % req.candidate_uris.size();
        }
    }
    ch.last_picked_index = idx;

    const std::string resolved = resolver_.resolve_path(req.candidate_uris[idx]);
    if (AssetUriResolver::classify_kind(resolved) != AssetMediaKind::Wav) {
        return false;
    }

    const bool started = backend_->play_channel_oneshot(
        req.channel,
        resolved,
        std::clamp(req.gain, 0.0f, 4.0f),
        req.mono_non_overlapping && req.retrigger_replaces
    );

    if (started && req.cooldown_sec > 0.0f) {
        ch.cooldown_remaining = req.cooldown_sec;
    }
    return started;
}

bool FxAudioBus::emit_random_mono(std::string_view channel,
                                  const std::vector<std::string>& uris,
                                  float gain,
                                  float cooldown_sec,
                                  bool retrigger_replaces) {
    FxPlayRequest req{
        .channel              = std::string(channel),
        .candidate_uris       = uris,
        .mono_non_overlapping = true,
        .retrigger_replaces   = retrigger_replaces,
        .gain                 = gain,
        .cooldown_sec         = cooldown_sec
    };
    return emit(req);
}