#pragma once
#include <allegro5/allegro.h>
#include <string_view>
#include <cstdio>

inline ALLEGRO_SHADER* load_glsl_shader(std::string_view frag_path, std::string_view vert_path = "assets/shader/default_vert.glsl") {
    ALLEGRO_SHADER* shader = al_create_shader(ALLEGRO_SHADER_GLSL);
    if (!shader) return nullptr;

    if (!al_attach_shader_source_file(shader, ALLEGRO_VERTEX_SHADER, vert_path.data())) {
        std::fprintf(stderr, "Vertex Shader Error (%s):\n%s\n", vert_path.data(), al_get_shader_log(shader));
        al_destroy_shader(shader);
        return nullptr;
    }
    if (!al_attach_shader_source_file(shader, ALLEGRO_FRAGMENT_SHADER, frag_path.data())) {
        std::fprintf(stderr, "Fragment Shader Error (%s):\n%s\n", frag_path.data(), al_get_shader_log(shader));
        al_destroy_shader(shader);
        return nullptr;
    }
    if (!al_build_shader(shader)) {
        std::fprintf(stderr, "Shader Link Error:\n%s\n", al_get_shader_log(shader));
        al_destroy_shader(shader);
        return nullptr;
    }
    return shader;
}
