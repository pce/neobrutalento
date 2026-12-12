#ifdef ENGINE_USE_SDL3
// src/gfx/ktx2_allegro.hpp
#pragma once
#include "core/asset_uri_resolver.hpp"
#include <allegro5/allegro.h>
#include <allegro5/allegro_memfile.h>
#include <entt/entt.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <span>
#include <string>
#include <vector>
#endif

struct Ktx2SliceView {
    uint32_t                 width        = 0u;
    uint32_t                 height       = 0u;
    uint32_t                 vk_format    = 0u; // e.g. 37 = VK_FORMAT_R8G8B8A8_UNORM
    bool                     is_ktx2      = false;
    std::span<const std::byte> level0_bytes{};
};

// Parses KTX2 (12-byte identifier + 68-byte header) or KTX1 (64-byte header) into a zero-copy span
[[nodiscard]] inline Ktx2SliceView parse_ktx2_level0_view(std::span<const std::byte> bytes) noexcept {
    constexpr std::array<std::byte, 12> kKtx2Magic{
        std::byte{0xAB}, std::byte{'K'}, std::byte{'T'}, std::byte{'X'},
        std::byte{' '}, std::byte{'2'}, std::byte{'0'}, std::byte{0xBB},
        std::byte{'\r'}, std::byte{'\n'}, std::byte{0x1A}, std::byte{'\n'}
    };

    auto read_u32_le = [&](size_t offset) noexcept -> uint32_t {
        if (offset + 4u > bytes.size()) return 0u;
        uint32_t v = 0u;
        std::memcpy(&v, bytes.data() + offset, sizeof(v));
        return v;
    };

    auto read_u64_le = [&](size_t offset) noexcept -> uint64_t {
        if (offset + 8u > bytes.size()) return 0u;
        uint64_t v = 0u;
        std::memcpy(&v, bytes.data() + offset, sizeof(v));
        return v;
    };

    if (bytes.size() >= 80u && std::equal(kKtx2Magic.begin(), kKtx2Magic.end(), bytes.begin())) {
        // KTX2 header layout:
        // [12..15] vkFormat, [16..19] typeSize, [20..23] pixelWidth, [24..27] pixelHeight,
        // [48..55] level0 byteOffset, [56..63] level0 byteLength
        const uint32_t vk_fmt  = read_u32_le(12u);
        const uint32_t w       = read_u32_le(20u);
        const uint32_t h       = read_u32_le(24u);
        const uint64_t off64   = read_u64_le(48u);
        const uint64_t len64   = read_u64_le(56u);

        if (w == 0u || h == 0u || off64 > bytes.size()) return {};
        const size_t off = static_cast<size_t>(off64);
        const size_t len = static_cast<size_t>(std::min<uint64_t>(len64, bytes.size() - off));

        return Ktx2SliceView{
            .width        = w,
            .height       = h,
            .vk_format    = vk_fmt,
            .is_ktx2      = true,
            .level0_bytes = bytes.subspan(off, len)
        };
    }

    return {};
}

// EnTT component describing a KTX2 texture asset to load into Allegro 5
struct Ktx2TextureSource {
    std::string uri;        // e.g. "assets://textures/orb_albedo.ktx2"
    int         flags = ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR;
    bool        dirty = true;
};

// EnTT component holding the resulting ALLEGRO_BITMAP* + backing file byte storage
struct Ktx2AllegroTexture {
    ALLEGRO_BITMAP*        bitmap = nullptr;
    uint32_t               width  = 0u;
    uint32_t               height = 0u;
    std::vector<std::byte> file_storage; // Keeps level0_bytes span valid during upload

    ~Ktx2AllegroTexture() {
        reset();
    }

    Ktx2AllegroTexture() = default;
    Ktx2AllegroTexture(const Ktx2AllegroTexture&) = delete;
    Ktx2AllegroTexture& operator=(const Ktx2AllegroTexture&) = delete;

    Ktx2AllegroTexture(Ktx2AllegroTexture&& other) noexcept
        : bitmap(other.bitmap)
        , width(other.width)
        , height(other.height)
        , file_storage(std::move(other.file_storage)) {
        other.bitmap = nullptr;
        other.width  = 0u;
        other.height = 0u;
    }

    Ktx2AllegroTexture& operator=(Ktx2AllegroTexture&& other) noexcept {
        if (this != &other) {
            reset();
            bitmap       = other.bitmap;
            width        = other.width;
            height       = other.height;
            file_storage = std::move(other.file_storage);
            other.bitmap = nullptr;
            other.width  = 0u;
            other.height = 0u;
        }
        return *this;
    }

    void reset() noexcept {
        if (bitmap) {
            al_destroy_bitmap(bitmap);
            bitmap = nullptr;
        }
        width  = 0u;
        height = 0u;
    }
};

// Loads raw RGBA8 KTX2 level-0 bytes directly into ALLEGRO_BITMAP* without intermediate pixel buffers
inline bool upload_ktx2_rgba8_to_allegro(std::span<const std::byte> file_bytes,
                                         int bitmap_flags,
                                         ALLEGRO_BITMAP*& io_bitmap,
                                         uint32_t& out_w,
                                         uint32_t& out_h) noexcept {
    constexpr uint32_t kVkFormatR8G8B8A8Unorm = 37u;
    const Ktx2SliceView view = parse_ktx2_level0_view(file_bytes);
    if (!view.is_ktx2 || view.width == 0u || view.height == 0u) return false;
    if (view.vk_format != kVkFormatR8G8B8A8Unorm) return false;

    const size_t expected_bytes = static_cast<size_t>(view.width) * view.height * 4u;
    if (view.level0_bytes.size() < expected_bytes) return false;

    if (!io_bitmap || out_w != view.width || out_h != view.height) {
        if (io_bitmap) {
            al_destroy_bitmap(io_bitmap);
            io_bitmap = nullptr;
        }
        const int prev_flags = al_get_new_bitmap_flags();
        al_set_new_bitmap_flags(bitmap_flags);
        io_bitmap = al_create_bitmap(static_cast<int>(view.width), static_cast<int>(view.height));
        al_set_new_bitmap_flags(prev_flags);
        if (!io_bitmap) return false;
        out_w = view.width;
        out_h = view.height;
    }

    ALLEGRO_LOCKED_REGION* locked = al_lock_bitmap(
        io_bitmap, ALLEGRO_PIXEL_FORMAT_ABGR_8888, ALLEGRO_LOCK_WRITEONLY);
    if (!locked) return false;

    const size_t src_row_bytes = static_cast<size_t>(view.width) * 4u;
    const auto* src_base = reinterpret_cast<const uint8_t*>(view.level0_bytes.data());
    auto* dst_base = static_cast<uint8_t*>(locked->data);

    for (uint32_t row = 0u; row < view.height; ++row) {
        std::memcpy(dst_base + static_cast<size_t>(row) * locked->pitch,
                    src_base + static_cast<size_t>(row) * src_row_bytes,
                    src_row_bytes);
    }

    al_unlock_bitmap(io_bitmap);
    return true;
}

// EnTT system stepping dirty Ktx2TextureSource entities into Ktx2AllegroTexture
inline void step_ktx2_allegro(entt::registry& reg, const AssetUriResolver& resolver) {
    for (auto [entity, src] : reg.view<Ktx2TextureSource>().each()) {
        if (!src.dirty) continue;

        auto& out = reg.get_or_emplace<Ktx2AllegroTexture>(entity);
        const std::string resolved = resolver.resolve_path(src.uri);

        std::ifstream ifs(resolved, std::ios::binary | std::ios::ate);
        if (ifs.is_open()) {
            const auto sz = static_cast<size_t>(ifs.tellg());
            out.file_storage.resize(sz);
            ifs.seekg(0, std::ios::beg);
            ifs.read(reinterpret_cast<char*>(out.file_storage.data()),
                     static_cast<std::streamsize>(sz));

            if (ifs.good()) {
                upload_ktx2_rgba8_to_allegro(
                    std::span<const std::byte>{out.file_storage},
                    src.flags,
                    out.bitmap,
                    out.width,
                    out.height);
            }
        }

        src.dirty = false;
    }
}