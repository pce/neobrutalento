#include "audio/playlist.hpp"
#include <cmath>
#include <algorithm>

void PlaylistEngine::mixer_postprocess_cb(void* buf, unsigned int samples, void* userdata) {
    auto* self = static_cast<PlaylistEngine*>(userdata);
    auto* pcm = static_cast<float*>(buf); // 32-bit float stereo interleaved

    // 1. Optional external API DSP manipulation before analysis
    if (self->dsp_hook) {
        self->dsp_hook(pcm, samples);
    }

    // 2. Single-pole Low-Pass (~150 Hz) + RMS Bass & Peak extraction (Zero-Copy)
    float sum_bass_sq = 0.0f;
    float max_peak = 0.0f;
    constexpr float alpha = 0.045f;

    for (unsigned int i = 0; i < samples; ++i) {
        float l = pcm[i * 2];
        float r = pcm[i * 2 + 1];

        self->lp_l += alpha * (l - self->lp_l);
        self->lp_r += alpha * (r - self->lp_r);

        float bass_mono = 0.5f * (self->lp_l + self->lp_r);
        sum_bass_sq += bass_mono * bass_mono;

        float peak = std::max(std::abs(l), std::abs(r));
        if (peak > max_peak) max_peak = peak;
    }

    float rms_bass = std::sqrt(sum_bass_sq / static_cast<float>(std::max(1u, samples)));
    self->raw_bass.store(std::clamp(rms_bass * 3.5f, 0.0f, 1.0f), std::memory_order_relaxed);
    self->raw_peak.store(std::clamp(max_peak, 0.0f, 1.0f), std::memory_order_relaxed);
}

bool PlaylistEngine::init(std::vector<std::string> initial_tracks) {
    if (!al_install_audio() || !al_init_acodec_addon()) return false;

    voice = al_create_voice(44100, ALLEGRO_AUDIO_DEPTH_FLOAT32, ALLEGRO_CHANNEL_CONF_2);
    mixer = al_create_mixer(44100, ALLEGRO_AUDIO_DEPTH_FLOAT32, ALLEGRO_CHANNEL_CONF_2);
    if (!voice || !mixer || !al_attach_mixer_to_voice(mixer, voice)) return false;

    // Reserve voices so SFX samples (al_play_sample) can also play concurrently
    al_set_default_mixer(mixer);
    al_reserve_samples(16);

    al_set_mixer_gain(mixer, master_gain);
    al_set_mixer_postprocess_callback(mixer, &PlaylistEngine::mixer_postprocess_cb, this);

    tracks = std::move(initial_tracks);
    if (!tracks.empty()) {
        load_track(0, true);
    }
    return true;
}

bool PlaylistEngine::load_track(int index, bool auto_play) {
    if (tracks.empty()) return false;
    int count = static_cast<int>(tracks.size());
    current_idx = ((index % count) + count) % count;

    if (stream) {
        al_set_audio_stream_playing(stream, false);
        al_detach_audio_stream(stream);
        al_destroy_audio_stream(stream);
        stream = nullptr;
    }

    stream = al_load_audio_stream(tracks[current_idx].c_str(), 4, 2048);
    if (!stream) return false;

    al_attach_audio_stream_to_mixer(stream, mixer);
    al_set_audio_stream_playmode(stream, ALLEGRO_PLAYMODE_ONCE);
    al_set_audio_stream_playing(stream, auto_play);
    is_playing = auto_play;
    return true;
}

void PlaylistEngine::toggle_play() {
    if (!stream) {
        load_track(current_idx, true);
        return;
    }
    is_playing = !is_playing;
    al_set_audio_stream_playing(stream, is_playing);
}

void PlaylistEngine::toggle_play_pause() {
    if (!stream) {
        load_track(current_idx, true);
        return;
    }
    is_playing = !is_playing;
    al_set_audio_stream_playing(stream, is_playing);
}

void PlaylistEngine::next() {
    load_track(current_idx + 1, true);
}

void PlaylistEngine::prev() {
    load_track(current_idx - 1, true);
}

void PlaylistEngine::set_volume(float vol) {
    master_gain = std::clamp(vol, 0.0f, 1.0f);
    if (mixer) {
        al_set_mixer_gain(mixer, master_gain);
    }
}

void PlaylistEngine::update(float dt) {
    // Auto-advance when current track finishes
    if (stream && is_playing && !al_get_audio_stream_playing(stream)) {
        if (loop_playlist || current_idx + 1 < static_cast<int>(tracks.size())) {
            next();
        } else {
            is_playing = false;
        }
    }

    // Fast attack, smooth decay envelope for 60/120fps shader & UI reactivity
    float target_bass = raw_bass.load(std::memory_order_relaxed);
    float target_peak = raw_peak.load(std::memory_order_relaxed);
    float rate = (target_bass > smooth_bass) ? 25.0f : 8.0f;

    smooth_bass += (target_bass - smooth_bass) * std::clamp(rate * dt, 0.0f, 1.0f);
    smooth_peak += (target_peak - smooth_peak) * std::clamp(rate * dt, 0.0f, 1.0f);
}

void PlaylistEngine::shutdown() {
    if (mixer) al_set_mixer_postprocess_callback(mixer, nullptr, nullptr);
    if (stream) {
        al_destroy_audio_stream(stream);
        stream = nullptr;
    }
    if (mixer) {
        al_destroy_mixer(mixer);
        mixer = nullptr;
    }
    if (voice) {
        al_destroy_voice(voice);
        voice = nullptr;
    }
    is_playing = false;
}
