#include "pipeline.hpp"
#include <algorithm>

void RenderPipeline::init(int w, int h) {
    width = w; height = h;
    al_set_new_bitmap_flags(ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);
    fbo_scene = al_create_bitmap(w, h);
    fbo_ping  = al_create_bitmap(w, h);
    fbo_pong  = al_create_bitmap(w, h);
}

void RenderPipeline::resize(int w, int h) {
    if (w <= 0 || h <= 0 || (w == width && h == height)) return;
    if (fbo_scene) al_destroy_bitmap(fbo_scene);
    if (fbo_ping)  al_destroy_bitmap(fbo_ping);
    if (fbo_pong)  al_destroy_bitmap(fbo_pong);
    init(w, h);
}

void RenderPipeline::add_pass(std::string_view id, ALLEGRO_SHADER* shader, std::vector<ShaderParam> params) {
    post_passes.push_back({id, shader, true, std::move(params)});
}

void RenderPipeline::set_render_scale(float scale) {
    this->scale = scale;
}

float RenderPipeline::get_scale() const {
    return scale;
}


void RenderPipeline::execute(const std::function<void()>& draw_scene_fn, const std::function<void()>& draw_ui_fn) {
    // 1. Szene (BgShader + Parallax + EnTT World) in fbo_scene rendern
    al_set_target_bitmap(fbo_scene);
    al_clear_to_color(al_map_rgb(17, 17, 17));
    draw_scene_fn();

    // 2. Variable Post-Processing-Kette (Ping-Pong)
    ALLEGRO_BITMAP* src = fbo_scene;
    ALLEGRO_BITMAP* dst = fbo_ping;
    float now = static_cast<float>(al_get_time());
    float res[2] = { static_cast<float>(width), static_cast<float>(height) };

    for (auto& pass : post_passes) {
        if (!pass.enabled || !pass.shader) continue;

        al_set_target_bitmap(dst);
        al_use_shader(pass.shader);
        
        // Alle variablen Shader-Parameter binden
        for (const auto& p : pass.params) {
            al_set_shader_float(p.name.data(), p.value);
        }
        al_set_shader_float("iTime", now);
        al_set_shader_float_vector("iResolution", 2, res, 1);

        al_draw_bitmap(src, 0, 0, 0);
        al_use_shader(nullptr);

        // Ping-Pong tauschen
        src = dst;
        dst = (dst == fbo_ping) ? fbo_pong : fbo_ping;
    }

    // 3. Finales Bild auf Backbuffer + gestochen scharfe Neobrutalismus-UI daruber
    al_set_target_backbuffer(al_get_current_display());
    al_draw_bitmap(src, 0, 0, 0);
    draw_ui_fn();
    al_flip_display();
}
