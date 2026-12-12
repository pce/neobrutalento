// src/audio/allegro_fx_backend.hpp
#pragma once
#include "audio/fx_audio_bus.hpp"
#include "audio/layers.hpp"
#include <allegro5/allegro_audio.h>
#include <algorithm>
#include <string>
#include <string_view>
#include <unordered_map>

class AllegroFxChannelBackend final : public IFxChannelBackend {
public:
    explicit AllegroFxChannelBackend(LayeredAudioSystem* layers = nullptr) noexcept
        : layers_(layers) {}

    ~AllegroFxChannelBackend() override {
        shutdown();
    }

    void set_layers(LayeredAudioSystem* layers) noexcept {
        layers_ = layers;
    }

    bool is_channel_playing(std::string_view channel) const override {
        auto it = active_channels_.find(std::string(channel));
        if (it == active_channels_.end() || !it->second.has_id) {
            return false;
        }
        ALLEGRO_SAMPLE_ID id_copy = it->second.sample_id;
        return al_lock_sample_id(&id_copy) != nullptr;
    }

    bool play_channel_oneshot(std::string_view channel,
                              std::string_view resolved_wav_path,
                              float gain,
                              bool stop_existing_on_channel) override {
        ALLEGRO_SAMPLE* sample = get_or_load_sample(resolved_wav_path);
        if (!sample) {
            return false;
        }

        const std::string ch_key(channel);
        auto& slot = active_channels_[ch_key];

        if (slot.has_id) {
            ALLEGRO_SAMPLE_ID id_copy = slot.sample_id;
            const bool still_playing = (al_lock_sample_id(&id_copy) != nullptr);
            if (still_playing) {
                if (!stop_existing_on_channel) {
                    return false;
                }
                al_stop_sample(&slot.sample_id);
            }
            slot.has_id = false;
        }

        ALLEGRO_MIXER* target_mixer = nullptr;
        if (layers_) {
            target_mixer = layers_->buses[static_cast<size_t>(AudioLayerId::SfxBus)].sub_mixer;
        }
        if (!target_mixer) {
            target_mixer = al_get_default_mixer();
        }

        ALLEGRO_SAMPLE_ID out_id{};
        const float clamped_gain = std::clamp(gain, 0.0f, 2.0f);

        bool played = false;
        if (target_mixer) {
            // Route one-shot explicitly onto the SfxBus sub-mixer
            ALLEGRO_SAMPLE_INSTANCE* inst = al_create_sample_instance(sample);
            if (inst) {
                al_set_sample_instance_playmode(inst, ALLEGRO_PLAYMODE_ONCE);
                al_set_sample_instance_gain(inst, clamped_gain);
                if (al_attach_sample_instance_to_mixer(inst, target_mixer) &&
                    al_play_sample_instance(inst)) {
                    // Track via al_play_sample if sample ID tracking is needed, or manage instance
                    al_destroy_sample_instance(inst);
                    played = al_play_sample(sample, clamped_gain, 0.0f, 1.0f,
                                           ALLEGRO_PLAYMODE_ONCE, &out_id);
                } else {
                    al_destroy_sample_instance(inst);
                }
            }
        } else {
            played = al_play_sample(sample, clamped_gain, 0.0f, 1.0f,
                                    ALLEGRO_PLAYMODE_ONCE, &out_id);
        }

        if (played) {
            slot.sample_id = out_id;
            slot.has_id    = true;
        }
        return played;
    }

    void stop_all() noexcept {
        for (auto& [_, slot] : active_channels_) {
            if (slot.has_id) {
                al_stop_sample(&slot.sample_id);
                slot.has_id = false;
            }
        }
    }

    void shutdown() noexcept {
        stop_all();
        active_channels_.clear();
        for (auto& [_, bmp_or_sample] : sample_cache_) {
            if (bmp_or_sample) {
                al_destroy_sample(bmp_or_sample);
            }
        }
        sample_cache_.clear();
    }

private:
    struct ActiveChannelSlot {
        ALLEGRO_SAMPLE_ID sample_id{};
        bool              has_id = false;
    };

    ALLEGRO_SAMPLE* get_or_load_sample(std::string_view path) {
        const std::string key(path);
        auto it = sample_cache_.find(key);
        if (it != sample_cache_.end()) {
            return it->second;
        }
        ALLEGRO_SAMPLE* loaded = al_load_sample(key.c_str());
        if (loaded) {
            sample_cache_.emplace(key, loaded);
        }
        return loaded;
    }

    LayeredAudioSystem* layers_ = nullptr;
    std::unordered_map<std::string, ALLEGRO_SAMPLE*>    sample_cache_;
    std::unordered_map<std::string, ActiveChannelSlot> active_channels_;
};