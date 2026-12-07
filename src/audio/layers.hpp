#pragma once
#include <allegro5/allegro_audio.h>
#include <array>
#include <string_view>
#include <algorithm>
#include "audio/playlist.hpp"

enum class AudioLayerId : uint8_t {
    Music = 0,   // Primary playlist tracks
    Ambient,     // Continuous looping bed (e.g. forest wind, space hum)
    FxStem,      // Dynamic intensity stem (e.g. extra drums/synth synced to game speed)
    SfxBus,      // One-shot collision & UI impacts
    COUNT
};

struct AudioLayerBus {
    ALLEGRO_MIXER* sub_mixer = nullptr;
    ALLEGRO_AUDIO_STREAM* loop_stream = nullptr;
    float gain = 1.0f;
    float target_gain = 1.0f;
    float fade_speed = 3.0f;
    bool muted = false;
};

struct LayeredAudioSystem {
    std::array<AudioLayerBus, static_cast<size_t>(AudioLayerId::COUNT)> buses{};

    bool init(PlaylistEngine& master_engine) {
        if (!master_engine.mixer) return false;

        for (size_t i = 0; i < buses.size(); ++i) {
            buses[i].sub_mixer = al_create_mixer(44100, ALLEGRO_AUDIO_DEPTH_FLOAT32, ALLEGRO_CHANNEL_CONF_2);
            if (!buses[i].sub_mixer) return false;
            al_attach_mixer_to_mixer(buses[i].sub_mixer, master_engine.mixer);
        }

        // Route one-shot al_play_sample() calls through the dedicated SfxBus sub-mixer
        al_set_default_mixer(buses[size_t(AudioLayerId::SfxBus)].sub_mixer);
        al_reserve_samples(16);
        return true;
    }

    // Stream a continuous looping audio layer (e.g. Ambient wind or FxStem layer)
    bool play_loop_layer(AudioLayerId layer, std::string_view full_path, float initial_gain = 0.8f) {
        auto& bus = buses[size_t(layer)];
        if (!bus.sub_mixer) return false;

        if (bus.loop_stream) {
            al_set_audio_stream_playing(bus.loop_stream, false);
            al_detach_audio_stream(bus.loop_stream);
            al_destroy_audio_stream(bus.loop_stream);
            bus.loop_stream = nullptr;
        }

        bus.loop_stream = al_load_audio_stream(full_path.data(), 4, 2048);
        if (!bus.loop_stream) return false;

        al_attach_audio_stream_to_mixer(bus.loop_stream, bus.sub_mixer);
        al_set_audio_stream_playmode(bus.loop_stream, ALLEGRO_PLAYMODE_LOOP);
        al_set_audio_stream_playing(bus.loop_stream, true);

        bus.gain = bus.target_gain = std::clamp(initial_gain, 0.0f, 1.0f);
        al_set_mixer_gain(bus.sub_mixer, bus.muted ? 0.0f : bus.gain);
        return true;
    }

    // Smoothly fade a layer in/out (e.g. fade FxStem up when player combo/speed rises!)
    void set_layer_target_gain(AudioLayerId layer, float target, float speed = 3.0f) {
        auto& bus = buses[size_t(layer)];
        bus.target_gain = std::clamp(target, 0.0f, 1.0f);
        bus.fade_speed = speed;
    }

    void toggle_mute(AudioLayerId layer) {
        auto& bus = buses[size_t(layer)];
        bus.muted = !bus.muted;
        if (bus.sub_mixer) {
            al_set_mixer_gain(bus.sub_mixer, bus.muted ? 0.0f : bus.gain);
        }
    }

    void set_muted(AudioLayerId layer, bool muted) {
        auto& bus = buses[size_t(layer)];
        bus.muted = muted;
        if (bus.sub_mixer) {
            al_set_mixer_gain(bus.sub_mixer, muted ? 0.0f : bus.gain);
        }
    }

    void update(float dt) {
        for (auto& bus : buses) {
            if (!bus.sub_mixer) continue;
            if (std::abs(bus.target_gain - bus.gain) > 0.001f) {
                bus.gain += (bus.target_gain - bus.gain) * std::clamp(bus.fade_speed * dt, 0.0f, 1.0f);
                al_set_mixer_gain(bus.sub_mixer, bus.muted ? 0.0f : bus.gain);
            }
        }
    }

    void shutdown() {
        for (auto& bus : buses) {
            if (bus.loop_stream) {
                al_destroy_audio_stream(bus.loop_stream);
                bus.loop_stream = nullptr;
            }
            if (bus.sub_mixer) {
                al_destroy_mixer(bus.sub_mixer);
                bus.sub_mixer = nullptr;
            }
        }
    }
};
