#pragma once
#include "core/asset_uri_resolver.hpp"
#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct FxPlayRequest {
    std::string              channel;               // e.g. "footsteps", "voice", "impact"
    std::vector<std::string> candidate_uris;        // 1+ URIs; random pick when size > 1
    bool                     mono_non_overlapping = true; // True = no overlapping playback on channel
    bool                     retrigger_replaces   = false; // True = stop current & play new; false = skip if busy
    float                    gain                 = 1.0f;
    float                    cooldown_sec         = 0.0f; // Minimum spacing between emissions
};

// Minimal channel interface implemented by your audio backend (SDL3 / mixer / engine bridge)
class IFxChannelBackend {
public:
    virtual ~IFxChannelBackend() = default;
    virtual bool is_channel_playing(std::string_view channel) const = 0;
    virtual bool play_channel_oneshot(std::string_view channel,
                                      std::string_view resolved_wav_path,
                                      float gain,
                                      bool stop_existing_on_channel) = 0;
};

class FxAudioBus {
public:
    explicit FxAudioBus(const AssetUriResolver& resolver, IFxChannelBackend* backend = nullptr) noexcept
        : resolver_(resolver), backend_(backend), rng_(std::random_device{}()) {}

    void set_backend(IFxChannelBackend* backend) noexcept { backend_ = backend; }

    void tick(float dt) noexcept;

    // Emits a single or randomly chosen one-shot on `req.channel` with mono-play enforcement
    bool emit(const FxPlayRequest& req);

    // Convenience helper for random non-overlapping one-shots on a channel
    bool emit_random_mono(std::string_view channel,
                          const std::vector<std::string>& uris,
                          float gain = 1.0f,
                          float cooldown_sec = 0.08f,
                          bool retrigger_replaces = false);

private:
    struct ChannelState {
        float  cooldown_remaining = 0.0f;
        size_t last_picked_index  = static_cast<size_t>(-1);
    };

    const AssetUriResolver& resolver_;
    IFxChannelBackend*      backend_ = nullptr;
    std::mt19937            rng_;
    std::unordered_map<std::string, ChannelState> channels_;
};
