// @tag: CORE // ASSET URI RESOLVER
// @title: AssetUriResolver & AssetMediaKind
// @desc: Unified header-only resolver mapping assets:// URIs and relative paths to platform asset directories.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>

enum class AssetMediaKind : uint8_t {
    Unknown = 0,
    Svg,
    Pmesh,
    Ktx2,
    Wav,
    Glsl,
    Slang
};

class AssetUriResolver {
public:
    std::filesystem::path root_dir{"assets"};

    void set_assets_root(std::filesystem::path root) {
        root_dir = std::move(root);
    }

    [[nodiscard]] const std::filesystem::path& assets_root() const noexcept {
        return root_dir;
    }

    /// Resolves `"assets://sub/file.ext"` or relative `"sub/file.ext"` into `<root_dir>/sub/file.ext`.
    /// Passes through already-absolute filesystem paths unchanged.
    [[nodiscard]] std::string resolve_path(std::string_view uri_or_rel_path) const {
        constexpr std::string_view kScheme = "assets://";
        std::string_view rel = uri_or_rel_path;

        if (rel.starts_with(kScheme)) {
            rel.remove_prefix(kScheme.size());
        } else {
            std::filesystem::path p(rel);
            if (p.is_absolute()) return p.lexically_normal().string();
        }

        while (!rel.empty() && (rel.front() == '/' || rel.front() == '\\')) {
            rel.remove_prefix(1);
        }
        return (root_dir / rel).lexically_normal().string();
    }

    /// Alias for `resolve_path` so both `.resolve()` and `.resolve_path()` work identically.
    [[nodiscard]] std::string resolve(std::string_view uri_or_rel_path) const {
        return resolve_path(uri_or_rel_path);
    }

    /// Classifies an asset URI or file path by its lowercase extension.
    [[nodiscard]] static AssetMediaKind classify_kind(std::string_view uri_or_path) noexcept {
        size_t dot = uri_or_path.rfind('.');
        if (dot == std::string_view::npos) return AssetMediaKind::Unknown;

        std::string ext(uri_or_path.substr(dot));
        for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

        if (ext == ".svg")   return AssetMediaKind::Svg;
        if (ext == ".pmesh") return AssetMediaKind::Pmesh;
        if (ext == ".ktx2")  return AssetMediaKind::Ktx2;
        if (ext == ".wav")   return AssetMediaKind::Wav;
        if (ext == ".glsl")  return AssetMediaKind::Glsl;
        if (ext == ".slang") return AssetMediaKind::Slang;
        return AssetMediaKind::Unknown;
    }
};

// Backward-compatible namespace alias for callers using `assets::AssetUriResolver`
namespace assets {
    using AssetUriResolver = ::AssetUriResolver;
    using AssetMediaKind   = ::AssetMediaKind;
} // namespace assets
