#pragma once
#include <allegro5/allegro.h>
#include <vector>
#include <string_view>
#include <functional>

struct ShaderParam {
    std::string_view name;
    float value;
};

struct PostPass {
    std::string_view id;
    ALLEGRO_SHADER* shader = nullptr;
    bool enabled = true;
    std::vector<ShaderParam> params; // Variabel steuerbar uber UI oder Audio-API!
};

struct RenderPipeline {
    ALLEGRO_BITMAP* fbo_scene = nullptr;
    ALLEGRO_BITMAP* fbo_ping = nullptr;
    ALLEGRO_BITMAP* fbo_pong = nullptr;
    int width = 1280, height = 720;

    std::vector<PostPass> post_passes; // Beliebig viele pp_* Shader einhangen

    void init(int w, int h);
    void resize(int w, int h);
    void add_pass(std::string_view id, ALLEGRO_SHADER* shader, std::vector<ShaderParam> params = {});
    
    // Fuhrt Szene -> alle aktiven PostPasses -> Backbuffer aus
    void execute(const std::function<void()>& draw_scene_fn, const std::function<void()>& draw_ui_fn);
};
