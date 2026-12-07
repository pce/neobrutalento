#pragma once
#include <allegro5/allegro.h>
#include <string>
#include <string_view>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include "core/input.hpp"
#include "core/str_fmt.hpp"
#include "render/pipeline.hpp"

enum class QualityPreset : uint8_t {
    Low = 0,    // 50% internal FBO scale, skip expensive post-FX
    Medium = 1, // 75% internal FBO scale
    High = 2    // 100% full resolution + full post-FX stack
};

struct GameSettings {
    int width = 1280;
    int height = 720;
    bool fullscreen = false;
    QualityPreset quality = QualityPreset::High;
    float master_volume = 0.85f;
    input::Map keymap = input::Map::make_default();

    void load(std::string_view path = "settings.ini") {
        ALLEGRO_CONFIG* cfg = al_load_config_file(std::string(path).c_str());
        if (!cfg) return;

        if (const char* v = al_get_config_value(cfg, "video", "width"))      width = std::max(640, std::atoi(v));
        if (const char* v = al_get_config_value(cfg, "video", "height"))     height = std::max(360, std::atoi(v));
        if (const char* v = al_get_config_value(cfg, "video", "fullscreen")) fullscreen = (std::atoi(v) != 0);
        if (const char* v = al_get_config_value(cfg, "video", "quality"))    quality = static_cast<QualityPreset>(std::clamp(std::atoi(v), 0, 2));
        if (const char* v = al_get_config_value(cfg, "audio", "volume"))     master_volume = std::clamp(static_cast<float>(std::atof(v)), 0.0f, 1.0f);

        for (size_t i = 0; i < static_cast<size_t>(input::Action::COUNT); ++i) {
            std::string key_name = str_fmt("action_%zu", i);
            if (const char* v = al_get_config_value(cfg, "input", key_name.c_str())) {
                int code = std::atoi(v);
                if (code > 0 && code < ALLEGRO_KEY_MAX) {
                    keymap.rebind_key(static_cast<input::Action>(i), code);
                }
            }
        }
        al_destroy_config(cfg);
    }

    void save(std::string_view path = "settings.ini") const {
        ALLEGRO_CONFIG* cfg = al_create_config();
        if (!cfg) return;

        al_set_config_value(cfg, "video", "width",      str_fmt("%d", width).c_str());
        al_set_config_value(cfg, "video", "height",     str_fmt("%d", height).c_str());
        al_set_config_value(cfg, "video", "fullscreen", fullscreen ? "1" : "0");
        al_set_config_value(cfg, "video", "quality",    str_fmt("%d", static_cast<int>(quality)).c_str());
        al_set_config_value(cfg, "audio", "volume",     str_fmt("%.3f", master_volume).c_str());

        for (size_t i = 0; i < static_cast<size_t>(input::Action::COUNT); ++i) {
            int code = keymap.primary_key(static_cast<input::Action>(i));
            al_set_config_value(cfg, "input", str_fmt("action_%zu", i).c_str(), str_fmt("%d", code).c_str());
        }

        al_save_config_file(std::string(path).c_str(), cfg);
        al_destroy_config(cfg);
    }

    void apply_quality_preset(RenderPipeline& pipeline) const {
        float scale = (quality == QualityPreset::Low) ? 0.5f : ((quality == QualityPreset::Medium) ? 0.75f : 1.0f);
        pipeline.set_render_scale(scale);
        for (auto& pass : pipeline.post_passes) {
            if (pass.id == "depth_of_field" || pass.id == "motion_blur") {
                pass.enabled = (quality == QualityPreset::High);
            }
        }
    }
};
