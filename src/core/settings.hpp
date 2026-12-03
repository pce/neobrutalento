#pragma once
#include <allegro5/allegro.h>
#include <cstdint>
#include <filesystem>
#include "core/input.hpp"
#include "render/pipeline.hpp"
#include "core/str_fmt.hpp"

enum class QualityPreset : uint8_t {
    Low = 0,    // Half-res background shader, post-FX off (ideal for Raspberry Pi / WebGL mobile)
    Medium = 1, // Native res, basic post-FX
    High = 2    // Full res + full raymarch steps + multi-pass post-FX
};

struct GameSettings {
    // Display
    int width = 1280;
    int height = 720;
    bool fullscreen = false;
    bool vsync = true;

    // Graphics Quality
    QualityPreset quality = QualityPreset::High;
    float shader_resolution_scale = 1.0f; // 0.5f on Low, 1.0f on High

    // Audio
    float master_volume = 0.85f;
    float sfx_volume = 1.0f;
    bool audio_reactive_fx = true;

    // Input Remapping
    KeyMapTable keymap = InputState::default_bindings();

    void apply_quality_preset(RenderPipeline& pipeline) {
        switch (quality) {
            case QualityPreset::Low:
                shader_resolution_scale = 0.5f;
                for (auto& p : pipeline.post_passes) p.enabled = false;
                break;
            case QualityPreset::Medium:
                shader_resolution_scale = 0.75f;
                for (size_t i = 0; i < pipeline.post_passes.size(); ++i)
                    pipeline.post_passes[i].enabled = (i == 0);
                break;
            case QualityPreset::High:
                shader_resolution_scale = 1.0f;
                for (auto& p : pipeline.post_passes) p.enabled = true;
                break;
        }
    }

    void apply_display(ALLEGRO_DISPLAY* display, RenderPipeline& pipeline) const {
        if (!display) return;
        al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, fullscreen);
        if (!fullscreen) {
            al_resize_display(display, width, height);
        }
        al_acknowledge_resize(display);
        pipeline.resize(al_get_display_width(display), al_get_display_height(display));
    }

    // Save/Load using Allegro's native cross-platform config serializer
    static std::filesystem::path config_file_path() {
        ALLEGRO_PATH* p = al_get_standard_path(ALLEGRO_USER_SETTINGS_PATH);
        std::filesystem::path dir(al_path_cstr(p, ALLEGRO_NATIVE_PATH_SEP));
        al_destroy_path(p);
        std::filesystem::create_directories(dir);
        return dir / "settings.cfg";
    }

    void save() const {
        ALLEGRO_CONFIG* cfg = al_create_config();
        al_set_config_value(cfg, "display", "width", std::to_string(width).c_str());
        al_set_config_value(cfg, "display", "height", std::to_string(height).c_str());
        al_set_config_value(cfg, "display", "fullscreen", fullscreen ? "1" : "0");
        al_set_config_value(cfg, "gfx", "quality", std::to_string(int(quality)).c_str());
        al_set_config_value(cfg, "audio", "master_volume", std::to_string(master_volume).c_str());

        for (size_t i = 0; i < keymap.size(); ++i) {
            std::string sec = str_fmt("input_{}", i);
            al_set_config_value(cfg, sec.c_str(), "key1", std::to_string(keymap[i].primary_key).c_str());
            al_set_config_value(cfg, sec.c_str(), "key2", std::to_string(keymap[i].secondary_key).c_str());
            al_set_config_value(cfg, sec.c_str(), "pad",  std::to_string(keymap[i].gamepad_button).c_str());
        }

        al_save_config_file(config_file_path().string().c_str(), cfg);
        al_destroy_config(cfg);
    }

    void load() {
        ALLEGRO_CONFIG* cfg = al_load_config_file(config_file_path().string().c_str());
        if (!cfg) return;

        auto get_int = [&](const char* s, const char* k, int def) {
            const char* v = al_get_config_value(cfg, s, k);
            return v ? std::stoi(v) : def;
        };
        auto get_float = [&](const char* s, const char* k, float def) {
            const char* v = al_get_config_value(cfg, s, k);
            return v ? std::stof(v) : def;
        };

        width         = get_int("display", "width", width);
        height        = get_int("display", "height", height);
        fullscreen    = get_int("display", "fullscreen", fullscreen ? 1 : 0) != 0;
        quality       = static_cast<QualityPreset>(get_int("gfx", "quality", int(quality)));
        master_volume = get_float("audio", "master_volume", master_volume);

        for (size_t i = 0; i < keymap.size(); ++i) {
            std::string sec = str_fmt("input_{}", i);
            keymap[i].primary_key    = get_int(sec.c_str(), "key1", keymap[i].primary_key);
            keymap[i].secondary_key  = get_int(sec.c_str(), "key2", keymap[i].secondary_key);
            keymap[i].gamepad_button = get_int(sec.c_str(), "pad",  keymap[i].gamepad_button);
        }

        al_destroy_config(cfg);
    }
};

