// src/gfx/ktx2_allegro_writer.hpp
#pragma once
#include <allegro5/allegro.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace ktx2_writer {

inline void append_u32_le(std::vector<uint8_t>& out, uint32_t v) {
    uint8_t b[4]{
        static_cast<uint8_t>(v & 0xFFu),
        static_cast<uint8_t>((v >> 8u) & 0xFFu),
        static_cast<uint8_t>((v >> 16u) & 0xFFu),
        static_cast<uint8_t>((v >> 24u) & 0xFFu)
    };
    out.insert(out.end(), std::begin(b), std::end(b));
}

inline void append_u64_le(std::vector<uint8_t>& out, uint64_t v) {
    append_u32_le(out, static_cast<uint32_t>(v & 0xFFFFFFFFULL));
    append_u32_le(out, static_cast<uint32_t>((v >> 32u) & 0xFFFFFFFFULL));
}

// Writes an ALLEGRO_BITMAP* as an uncompressed KTX2 (VK_FORMAT_R8G8B8A8_UNORM = 37) file.
// Returns true on success.
inline bool save_allegro_bitmap_as_ktx2_rgba8(ALLEGRO_BITMAP* bmp,
                                               const std::filesystem::path& dst_path) {
    if (!bmp) return false;

    const int w_i = al_get_bitmap_width(bmp);
    const int h_i = al_get_bitmap_height(bmp);
    if (w_i <= 0 || h_i <= 0) return false;

    const uint32_t width  = static_cast<uint32_t>(w_i);
    const uint32_t height = static_cast<uint32_t>(h_i);
    const size_t row_bytes = static_cast<size_t>(width) * 4u;
    const size_t level0_bytes = row_bytes * static_cast<size_t>(height);

    ALLEGRO_LOCKED_REGION* locked = al_lock_bitmap(
        bmp, ALLEGRO_PIXEL_FORMAT_ABGR_8888, ALLEGRO_LOCK_READONLY);
    if (!locked) return false;

    // KTX2 layout:
    // - 12 bytes: KTX2 magic identifier
    // - 68 bytes: KTX2 header (total header = 80 bytes)
    // - 24 bytes: 1 level index entry (byteOffset, byteLength, uncompressedByteLength)
    //   -> level0 starts right at offset 80 + 24 = 104 bytes.
    constexpr uint64_t kLevel0Offset = 80ULL + 24ULL;
    constexpr uint32_t kVkFormatR8G8B8A8Unorm = 37u;

    std::vector<uint8_t> blob;
    blob.reserve(static_cast<size_t>(kLevel0Offset) + level0_bytes);

    // 1. 12-byte KTX2 identifier
    constexpr std::array<uint8_t, 12> kMagic{
        0xAB, 'K', 'T', 'X', ' ', '2', '0', 0xBB, '\r', '\n', 0x1A, '\n'
    };
    blob.insert(blob.end(), kMagic.begin(), kMagic.end());

    // 2. 68-byte KTX2 header fields (little-endian)
    append_u32_le(blob, kVkFormatR8G8B8A8Unorm); // [12..15] vkFormat
    append_u32_le(blob, 1u);                      // [16..19] typeSize (1 byte per RGBA8 channel)
    append_u32_le(blob, width);                   // [20..23] pixelWidth
    append_u32_le(blob, height);                  // [24..27] pixelHeight
    append_u32_le(blob, 0u);                      // [28..31] pixelDepth (0 for 2D)
    append_u32_le(blob, 0u);                      // [32..35] layerCount (0 = non-array)
    append_u32_le(blob, 1u);                      // [36..39] faceCount
    append_u32_le(blob, 1u);                      // [40..43] levelCount
    append_u32_le(blob, 0u);                      // [44..47] supercompressionScheme (0 = none)

    // [48..55] dataFormatDescriptor byteOffset, [56..63] byteLength (0 when none)
    append_u64_le(blob, 0ULL);
    append_u64_le(blob, 0ULL);
    // [64..71] keyValueData byteOffset, [72..79] byteLength (0 when none)
    append_u64_le(blob, 0ULL);
    append_u64_le(blob, 0ULL);
    // [80..87] supercompressionGlobalData byteOffset, [88..95] byteLength (0 when none)
    append_u64_le(blob, 0ULL);
    append_u64_le(blob, 0ULL);

    // 3. Level 0 index entry (24 bytes, right after 80-byte header -> [80..103])
    append_u64_le(blob, kLevel0Offset);
    append_u64_le(blob, static_cast<uint64_t>(level0_bytes));
    append_u64_le(blob, static_cast<uint64_t>(level0_bytes));

    // 4. Copy rows from locked Allegro bitmap into blob
    const size_t start_data_idx = blob.size();
    blob.resize(start_data_idx + level0_bytes);

    const auto* src_base = static_cast<const uint8_t*>(locked->data);
    uint8_t* dst_base = blob.data() + start_data_idx;

    for (uint32_t y = 0u; y < height; ++y) {
        std::memcpy(dst_base + static_cast<size_t>(y) * row_bytes,
                    src_base + static_cast<size_t>(y) * static_cast<size_t>(locked->pitch),
                    row_bytes);
    }

    al_unlock_bitmap(bmp);

    std::error_code ec;
    if (!dst_path.parent_path().empty()) {
        std::filesystem::create_directories(dst_path.parent_path(), ec);
    }

    std::ofstream ofs(dst_path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    ofs.write(reinterpret_cast<const char*>(blob.data()), static_cast<std::streamsize>(blob.size()));
    return ofs.good();
}

} // namespace ktx2_writer