// @tag: SHADER // BACKEND LOADER
// @title: ShaderLoader
// @desc: Multi-backend & domain-aware shader resolver supporting GLSL ES, GLSL 330, Vulkan, and Apple Metal (.metal).
#pragma once

#include <allegro5/allegro.h>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include "core/assets.hpp"

enum class ShaderBackend : uint8_t {
    GlslEs,    // assets/shaders/glsl_es/    (Emscripten WebGL)
    Glsl330,   // assets/shaders/glsl_330/   (Desktop OpenGL 3.3+)
    Vulkan,    // assets/shaders/vulkan/     (Desktop Vulkan SPIR-V / GLSL 450)
    VulkanEs,  // assets/shaders/vulkan_es/  (Mobile Vulkan ES)
    Metal      // assets/shaders/metal/      (Apple macOS / iOS / tvOS MSL)
};

enum class ShaderDomain : uint8_t {
    Common,    // common/
    Bg,        // bg/
    World,     // world/
    Pp,        // pp/
    Ui         // ui/
};

struct ShaderLoader {
    /// Selects the active shader backend at compile time based on target platform.
    static constexpr ShaderBackend default_backend() {
#if defined(__EMSCRIPTEN__)
        return ShaderBackend::GlslEs;
#elif defined(ALLEGRO_IPHONE) || defined(ALLEGRO_TVOS) || defined(__APPLE__)
        return ShaderBackend::Metal;
#else
        return ShaderBackend::Glsl330;
#endif
    }

    static constexpr std::string_view backend_dir(ShaderBackend backend) {
        switch (backend) {
            case ShaderBackend::GlslEs:   return "shaders/glsl_es";
            case ShaderBackend::Glsl330:  return "shaders/glsl_330";
            case ShaderBackend::Vulkan:   return "shaders/vulkan";
            case ShaderBackend::VulkanEs: return "shaders/vulkan_es";
            case ShaderBackend::Metal:    return "shaders/metal";
        }
        return "shaders/glsl_es";
    }

    static constexpr std::string_view domain_dir(ShaderDomain domain) {
        switch (domain) {
            case ShaderDomain::Common: return "common";
            case ShaderDomain::Bg:     return "bg";
            case ShaderDomain::World:  return "world";
            case ShaderDomain::Pp:     return "pp";
            case ShaderDomain::Ui:     return "ui";
        }
        return "pp";
    }

    /// Swaps `.glsl` extension to `.metal` when resolving for `ShaderBackend::Metal`.
    static std::string normalize_ext(std::string_view filename, ShaderBackend backend) {
        std::string name(filename);
        if (backend == ShaderBackend::Metal && name.ends_with(".glsl")) {
            name.replace(name.size() - 5, 5, ".metal");
        }
        return name;
    }

    /// Resolves `shaders/<backend>/<domain>/<file>` with automatic fallback to `Glsl330` on macOS
    /// if a `.metal` file has not been compiled via `slangc` yet.
    static std::string resolve_rel(const AssetManager& assets, ShaderDomain domain,
                                   std::string_view filename,
                                   ShaderBackend backend = default_backend()) {
        std::string b_dir(backend_dir(backend));
        std::string d_dir(domain_dir(domain));
        std::string file = normalize_ext(filename, backend);

        // 1. Preferred: shaders/<backend>/<domain>/<filename>
        std::string p1 = b_dir + "/" + d_dir + "/" + file;
        if (std::filesystem::exists(assets.resolve(p1))) return p1;

        // 2. Backend root fallback: shaders/<backend>/<filename>
        std::string p2 = b_dir + "/" + file;
        if (std::filesystem::exists(assets.resolve(p2))) return p2;

        // 3. macOS OpenGL fallback when Metal shader isn't generated yet
        if (backend == ShaderBackend::Metal) {
            std::string gl_file(filename);
            std::string p_gl = "shaders/glsl_330/" + d_dir + "/" + gl_file;
            if (std::filesystem::exists(assets.resolve(p_gl))) return p_gl;
        }

        // 4. Legacy flat fallback: shaders/<filename>
        return "shaders/" + std::string(filename);
    }

    /// Loads & caches a vertex + fragment shader pair via `AssetManager`.
    static ALLEGRO_SHADER* load(AssetManager& assets, ShaderDomain domain,
                                std::string_view frag_file,
                                std::string_view vert_file = "vert_default.glsl",
                                ShaderBackend backend = default_backend()) {
        std::string frag_rel = resolve_rel(assets, domain, frag_file, backend);
        std::string vert_rel = resolve_rel(assets, ShaderDomain::Common, vert_file, backend);
        return assets.get_shader(frag_rel, vert_rel);
    }
};
