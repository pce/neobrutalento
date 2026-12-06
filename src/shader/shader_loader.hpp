#pragma once
#include <allegro5/allegro.h>
#include <string>
#include <string_view>
#include <filesystem>
#include "core/assets.hpp"

enum class ShaderBackend : uint8_t {
    GlslEs,   // assets/shaders/glsl_es/
    Glsl330,  // assets/shaders/glsl_330/
    Vulkan    // assets/shaders/vulkan/
};

enum class ShaderDomain : uint8_t {
    Common,   // common/
    Bg,       // bg/
    World,    // world/
    Pp        // pp/
};

struct ShaderLoader {
    static constexpr ShaderBackend default_backend() {
#if defined(__EMSCRIPTEN__)
        return ShaderBackend::GlslEs;
#elif defined(ALLEGRO_IPHONE) || defined(ALLEGRO_TVOS)
        return ShaderBackend::Vulkan;
#else
        return ShaderBackend::Glsl330;
#endif
    }

    static constexpr std::string_view backend_dir(ShaderBackend backend) {
        switch (backend) {
            case ShaderBackend::GlslEs:  return "shaders/glsl_es";
            case ShaderBackend::Glsl330: return "shaders/glsl_330";
            case ShaderBackend::Vulkan:  return "shaders/vulkan";
        }
        return "shaders/glsl_es";
    }

    static constexpr std::string_view domain_dir(ShaderDomain domain) {
        switch (domain) {
            case ShaderDomain::Common: return "common";
            case ShaderDomain::Bg:     return "bg";
            case ShaderDomain::World:  return "world";
            case ShaderDomain::Pp:     return "pp";
        }
        return "pp";
    }

    // Resolves shaders/<backend>/<domain>/<file> with graceful fallback during migration
    static std::string resolve_rel(const AssetManager& assets, ShaderDomain domain,
                                   std::string_view filename,
                                   ShaderBackend backend = default_backend()) {
        std::string b_dir(backend_dir(backend));
        std::string d_dir(domain_dir(domain));
        std::string file(filename);

        // 1. Preferred: shaders/<backend>/<domain>/<filename>
        std::string p1 = b_dir + "/" + d_dir + "/" + file;
        if (std::filesystem::exists(assets.resolve(p1))) return p1;

        // 2. Fallback: shaders/<backend>/<filename>
        std::string p2 = b_dir + "/" + file;
        if (std::filesystem::exists(assets.resolve(p2))) return p2;

        // 3. Legacy flat fallback: shaders/<filename>
        return "shaders/" + file;
    }

    static ALLEGRO_SHADER* load(AssetManager& assets, ShaderDomain domain,
                                std::string_view frag_file,
                                std::string_view vert_file = "vert_default.glsl",
                                ShaderBackend backend = default_backend()) {
        std::string frag_rel = resolve_rel(assets, domain, frag_file, backend);
        std::string vert_rel = resolve_rel(assets, ShaderDomain::Common, vert_file, backend);
        return assets.get_shader(frag_rel, vert_rel);
    }
};
