#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <vector>
#include <string>
#include <atomic>
#include <functional>

struct PlaylistEngine {
    ALLEGRO_VOICE* voice = nullptr;
    ALLEGRO_MIXER* mixer = nullptr;
    ALLEGRO_AUDIO_STREAM* stream = nullptr;

    std::vector<std::string> tracks;
    int current_idx = 0;
    bool is_playing = false;
    bool loop_playlist = true;
    float master_gain = 0.85f;

    // Real-time thread-safe energy outputs (read by Shaders, UI & EnTT)
    std::atomic<float> raw_bass{0.0f};
    std::atomic<float> raw_peak{0.0f};
    float smooth_bass = 0.0f;
    float smooth_peak = 0.0f;

    // Extensible API hook for future real-time DSP / audio manipulation
    std::function<void(float* stereo_pcm, unsigned int samples)> dsp_hook;

    // Internal audio-thread low-pass filter state
    float lp_l = 0.0f;
    float lp_r = 0.0f;

    bool init(std::vector<std::string> initial_tracks = {});
    bool load_track(int index, bool auto_play = true);
    void toggle_play();
    void toggle_play_pause();
    void next();
    void prev();
    void set_volume(float vol);
    void update(float dt);
    void shutdown();

    static void mixer_postprocess_cb(void* buf, unsigned int samples, void* userdata);
};
