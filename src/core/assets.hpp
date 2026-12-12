// @tag: CORE // ASSETS
// @title: AssetManager
// @desc:


#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <cstdio>
#include "core/str_fmt.hpp"

struct AssetManager {
    std::filesystem::path root_dir;

    struct ShaderEntry {
        ALLEGRO_SHADER* ptr = nullptr;
        std::string vert_rel;
        std::filesystem::file_time_type last_write{};
    };

    std::unordered_map<std::string, ShaderEntry> shaders;
    std::unordered_map<std::string, ALLEGRO_BITMAP*> bitmaps;
    std::unordered_map<std::string, ALLEGRO_SAMPLE*> samples;
    std::unordered_map<std::string, ALLEGRO_FONT*> fonts;

    void init() {
#ifdef __EMSCRIPTEN__
        root_dir = "/assets";
#else
        ALLEGRO_PATH* res = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
        std::filesystem::path base(al_path_cstr(res, ALLEGRO_NATIVE_PATH_SEP));
        al_destroy_path(res);

        if (std::filesystem::exists(base / "assets")) {
            root_dir = base / "assets";
        } else if (std::filesystem::exists(base.parent_path() / "assets")) {
            root_dir = base.parent_path() / "assets";
        } else {
            root_dir = std::filesystem::current_path() / "assets";
        }
#endif
    }

    std::string resolve(std::string_view rel_path) const {
        return (root_dir / rel_path).lexically_normal().string();
    }

    ALLEGRO_SHADER* get_shader(std::string_view frag_rel, std::string_view vert_rel = "shaders/default_vert.glsl") {
        std::string key(frag_rel);
        if (auto it = shaders.find(key); it != shaders.end()) return it->second.ptr;

        std::string frag_full = resolve(frag_rel);
        std::string vert_full = resolve(vert_rel);

        ALLEGRO_SHADER* sh = al_create_shader(ALLEGRO_SHADER_AUTO);
        if (!sh) return nullptr;

        if (!al_attach_shader_source_file(sh, ALLEGRO_VERTEX_SHADER, vert_full.c_str()) ||
            !al_attach_shader_source_file(sh, ALLEGRO_PIXEL_SHADER, frag_full.c_str()) ||
            !al_build_shader(sh)) {
            std::fprintf(stderr, "[AssetManager] Shader error (%s):\n%s\n", frag_full.c_str(), al_get_shader_log(sh));
            al_destroy_shader(sh);
            return nullptr;
        }

        std::error_code ec;
        auto mtime = std::filesystem::last_write_time(frag_full, ec);
        shaders[key] = ShaderEntry{ sh, std::string(vert_rel), mtime };
        return sh;
    }

    void hot_reload_shaders() {
#ifndef __EMSCRIPTEN__
        std::error_code ec;
        for (auto& [frag_rel, entry] : shaders) {
            std::string frag_full = resolve(frag_rel);
            auto mtime = std::filesystem::last_write_time(frag_full, ec);
            if (!ec && mtime != entry.last_write) {
                entry.last_write = mtime;
                ALLEGRO_SHADER* fresh = al_create_shader(ALLEGRO_SHADER_GLSL);
                if (al_attach_shader_source_file(fresh, ALLEGRO_VERTEX_SHADER, resolve(entry.vert_rel).c_str()) &&
                    al_attach_shader_source_file(fresh, ALLEGRO_PIXEL_SHADER, frag_full.c_str()) &&
                    al_build_shader(fresh)) {
                    al_destroy_shader(entry.ptr);
                    entry.ptr = fresh;
                    std::printf("[AssetManager] Hot-reloaded: %s\n", frag_rel.c_str());
                } else {
                    std::fprintf(stderr, "[AssetManager] Reload failed (%s):\n%s\n", frag_rel.c_str(), al_get_shader_log(fresh));
                    al_destroy_shader(fresh);
                }
            }
        }
#endif
    }

    ALLEGRO_BITMAP* get_bitmap(std::string_view rel_path) {
        std::string key(rel_path);
        if (auto it = bitmaps.find(key); it != bitmaps.end()) return it->second;
        ALLEGRO_BITMAP* bmp = al_load_bitmap(resolve(rel_path).c_str());
        return bitmaps[key] = bmp;
    }

    ALLEGRO_SAMPLE* get_sample(std::string_view rel_path) {
        std::string key(rel_path);
        if (auto it = samples.find(key); it != samples.end()) return it->second;
        ALLEGRO_SAMPLE* smp = al_load_sample(resolve(rel_path).c_str());
        return samples[key] = smp;
    }

    ALLEGRO_FONT* get_font(std::string_view rel_path, int size) {
        ALLEGRO_FONT* f = nullptr;
        std::string key = str_fmt("%s#%d", std::string(rel_path).c_str(), size);
        if (auto it = fonts.find(key); it != fonts.end()) return it->second;
#ifdef HAS_ALLEGRO_TTF
#ifdef ALLEGRO_TTF
        f = al_load_ttf_font(resolve(rel_path).c_str(), size, 0);
#endif
#endif
        return fonts[key] = f ? f : al_create_builtin_font();
    }

    void destroy_all() {
        for (auto& [_, s] : shaders) if (s.ptr) al_destroy_shader(s.ptr);
        for (auto& [_, b] : bitmaps) if (b) al_destroy_bitmap(b);
        for (auto& [_, s] : samples) if (s) al_destroy_sample(s);
        for (auto& [_, f] : fonts)   if (f) al_destroy_font(f);
        shaders.clear();
        bitmaps.clear();
        samples.clear();
        fonts.clear();
    }
};
