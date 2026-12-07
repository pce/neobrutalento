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
    ALLEGRO_BITMAP* fbo_ping  = nullptr;
    ALLEGRO_BITMAP* fbo_pong  = nullptr;

    int width  = 0;
    int height = 0;
    float scale = 1.0f;

    std::vector<PostPass> post_passes;

    void init(int w, int h);
    void resize(int w, int h);
    void set_render_scale(float s);
    float get_scale() const;
    void add_pass(std::string_view id, ALLEGRO_SHADER* shader, std::vector<ShaderParam> params = {});
    void execute(const std::function<void()>& draw_world, const std::function<void()>& draw_ui);
    void shutdown();
};


